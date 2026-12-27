#include "store.hpp"

#include <csignal>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
#include <sys/resource.h>

static bool testPartialWrite(bool deleting) {
    const std::string path{"partial_write_test.log"};
    std::filesystem::remove(path);

    {
        Store store{path};
        store.set("name", "Sam");
    }
    const auto originalSize = std::filesystem::file_size(path);

    {
        Store store{path};
        // Allow only the first few bytes of the next record to reach disk.
        rlimit original{};
        if (getrlimit(RLIMIT_FSIZE, &original) != 0) {
            throw std::runtime_error("Cannot read file size limit");
        }
        auto limited = original;
        limited.rlim_cur = originalSize + 5;
        if (setrlimit(RLIMIT_FSIZE, &limited) != 0) {
            throw std::runtime_error("Cannot limit file size");
        }

        bool failed = false;
        try {
            if (deleting) {
                store.remove("name");
            } else {
                store.set("name", "Bob");
            }
        } catch (const std::runtime_error&) {
            failed = true;
        }

        // Simulate space becoming available before the Store destructor runs.
        if (setrlimit(RLIMIT_FSIZE, &original) != 0) {
            throw std::runtime_error("Cannot restore file size limit");
        }
        if (!failed || store.get("name") != "Sam") {
            std::cerr << "Failed append was accepted or changed memory\n";
            return false;
        }
    }

    // Check before reopening so startup recovery cannot hide a partial write.
    if (std::filesystem::file_size(path) != originalSize) {
        std::cerr << "Failed " << (deleting ? "DELETE" : "SET") << " left bytes in the log\n";
        return false;
    }
    Store reopened{path};
    if (reopened.get("name") != "Sam") {
        std::cerr << "Original value lost after a failed append\n";
        return false;
    }
    return true;
}

int main() {
    // Turn file size limit violations into write errors in this test process.
    if (std::signal(SIGXFSZ, SIG_IGN) == SIG_ERR) {
        return 1;
    }
    return testPartialWrite(false) && testPartialWrite(true) ? 0 : 1;
}
