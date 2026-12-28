#include "store.hpp"

#include <cerrno>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <sys/stat.h>
#include <vector>

enum class Target { File, Directory };
static Target target;
static std::vector<int> pendingErrors;
static int calls;

// Only this executable redirects fsync. All other writes and syncs are real.
extern "C" int __real_fsync(int fd);
extern "C" int __wrap_fsync(int fd) {
    struct stat info{};
    if (fstat(fd, &info) == -1) {
        return -1;
    }
    if (S_ISDIR(info.st_mode) == (target == Target::Directory)) {
        ++calls;
        if (!pendingErrors.empty()) {
            errno = pendingErrors.back();
            pendingErrors.pop_back();
            return -1;
        }
    }
    return __real_fsync(fd);
}

static void expectFailure(auto operation) {
    try {
        operation();
    } catch (const std::runtime_error&) {
        return;
    }
    throw std::runtime_error("Expected operation to fail");
}

static void expectSyncFailure(Target type, auto operation, std::size_t failures = 1) {
    target = type;
    pendingErrors.assign(failures, EIO);
    expectFailure(operation);
    if (!pendingErrors.empty()) {
        throw std::runtime_error("Expected fsync failure was never triggered");
    }
}

static void testFailedRollback() {
    const std::string path{"fsync_rollback_test.log"};
    std::filesystem::remove(path);
    {
        Store store{path};
        store.set("name", "Sam");
        const auto size = std::filesystem::file_size(path);

        // Fail both the append and the sync after truncating the log.
        expectSyncFailure(Target::File, [&] { store.set("name", "Bob"); }, 2);
        expectFailure([&] { store.set("name", "Max"); });
        expectFailure([&] { store.remove("name"); });
        expectFailure([&] { store.compact(); });
        if (store.get("name") != "Sam" || std::filesystem::file_size(path) != size) {
            throw std::runtime_error("Failed rollback changed memory or log size");
        }
    }

    Store reopened{path};
    if (reopened.get("name") != "Sam") {
        throw std::runtime_error("Failed rollback changed replayed value");
    }
    reopened.set("name", "Max");
}

static void testSync() {
    const std::string path{"fsync_test.log"};
    std::filesystem::remove(path);
    expectSyncFailure(Target::Directory, [&] { Store store{path}; });

    {
        Store store{path};
        target = Target::File;
        pendingErrors = {EINTR};
        calls = 0;
        store.set("name", "Sam");
        if (calls != 2) {
            throw std::runtime_error("Interrupted fsync was not retried");
        }

        const auto size = std::filesystem::file_size(path);
        for (bool deleting : {false, true}) {
            expectSyncFailure(Target::File, [&] {
                if (deleting) {
                    store.remove("name");
                } else {
                    store.set("name", "Bob");
                }
            });
            if (store.get("name") != "Sam" || std::filesystem::file_size(path) != size) {
                throw std::runtime_error("Failed append changed memory or log size");
            }
        }
    }

    {
        Store store{path};
        if (store.get("name") != "Sam") {
            throw std::runtime_error("Failed append changed replayed value");
        }

        store.set("name", "Bob");
        const auto size = std::filesystem::file_size(path);
        expectSyncFailure(Target::File, [&] { store.compact(); });
        if (std::filesystem::file_size(path) != size) {
            throw std::runtime_error("Unsynced temporary log replaced the original");
        }

        // Directory sync happens after rename. Later writes must use the new log.
        expectSyncFailure(Target::Directory, [&] { store.compact(); });
        if (std::filesystem::file_size(path) >= size) {
            throw std::runtime_error("Expected compacted log after rename");
        }
        store.set("city", "Paris");
    }

    Store reopened{path};
    if (reopened.get("name") != "Bob" || reopened.get("city") != "Paris") {
        throw std::runtime_error("Lost data after compaction sync failure");
    }
}

int main() {
    try {
        testSync();
        testFailedRollback();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
