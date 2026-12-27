#include "store.hpp"

#include <cstddef>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

static bool testPersistence() {
    const std::string path{"store_test.log"};
    std::filesystem::remove(path);

    {
        Store store{path};
        store.set("name", "satch");
        store.set("city", "paris");
        store.set("first name", "Sam");
        store.remove("name");

        auto removed = store.get("name");
        if (removed) {
            std::cerr << "key still there right after remove: " << *removed << '\n';
            return false;
        }
    }

    const auto sizeBefore = std::filesystem::file_size(path);
    // A second Store on the same log acts as a restart.
    Store store{path};
    const auto sizeAfter = std::filesystem::file_size(path);
    if (sizeBefore != sizeAfter) {
        std::cerr << "log size changed during restart: " << sizeBefore << " -> " << sizeAfter
                  << " bytes\n";
        return false;
    }

    auto deleted = store.get("name");
    if (deleted) {
        std::cerr << "deleted key came back after restart: " << *deleted << '\n';
        return false;
    }

    // Without this, a store that loaded nothing would also pass.
    auto kept = store.get("city");
    if (!kept) {
        std::cerr << "kept key is missing after restart\n";
        return false;
    }
    if (*kept != "paris") {
        std::cerr << "kept key has the wrong value after restart: " << *kept << '\n';
        return false;
    }

    if (store.get("first name") != "Sam") {
        std::cerr << "key with a space is missing or wrong after restart\n";
        return false;
    }

    return true;
}

static bool testInvalidPath() {
    // The folder doesn't exist, so opening the log must throw.
    try {
        Store badStore{"nope/x.log"};
        std::cerr << "no exception when the log could not be opened\n";
        return false;
    } catch (const std::exception&) {
    }

    return true;
}

static bool testCrashRecovery() {
    // Simulate a crash halfway through a write.
    const std::string path{"store_crash_test.log"};
    std::filesystem::remove(path);

    {
        Store store{path};
        store.set("name", "satch");
    }

    const auto originalSize = std::filesystem::file_size(path);

    {
        std::ofstream out{path, std::ios::app};
        // The header promises a 5-byte value, but only 2 bytes were written.
        out << "SET 4 5 1563483251\nnameSa" << std::flush;
        if (!out) {
            std::cerr << "could not append the incomplete record\n";
            return false;
        }
    }

    Store recovered{path};
    if (recovered.get("name") != "satch") {
        std::cerr << "original key is missing or wrong after crash recovery\n";
        return false;
    }

    const auto recoveredSize = std::filesystem::file_size(path);
    if (recoveredSize != originalSize) {
        std::cerr << "incomplete record was not removed: expected " << originalSize
                  << " bytes, got " << recoveredSize << '\n';
        return false;
    }

    return true;
}

static bool testCompaction() {
    // Overwritten and deleted records are dead weight that compaction should drop.
    const std::string path{"store_compact_test.log"};
    std::filesystem::remove(path);

    {
        Store store{path};
        store.set("name", "Bob");
        store.set("name", "Sam");
        store.set("city", "Paris");
        store.remove("city");

        const auto sizeBeforeCompact = std::filesystem::file_size(path);
        store.compact();
        const auto sizeAfterCompact = std::filesystem::file_size(path);
        if (sizeAfterCompact >= sizeBeforeCompact) {
            std::cerr << "log did not shrink after compaction: " << sizeBeforeCompact << " -> "
                      << sizeAfterCompact << " bytes\n";
            return false;
        }

        // Compaction replaces the log file, so later writes must reach the new one.
        store.set("country", "France");
    }

    // Reopen so the checks read the log, not the original store's memory.
    Store compacted{path};
    if (compacted.get("name") != "Sam") {
        std::cerr << "live key is missing or wrong after compaction\n";
        return false;
    }
    if (compacted.get("city")) {
        std::cerr << "deleted key came back after compaction\n";
        return false;
    }
    if (compacted.get("country") != "France") {
        std::cerr << "key written after compaction is missing or wrong\n";
        return false;
    }

    return true;
}

static bool testTornRecords() {
    // A crash can cut a record off at any byte, including inside its header.
    const std::string path{"store_torn_test.log"};
    for (const std::string record :
         {"SET 4 5 1563483251\nnameSammy\n", "DELETE 4 2957071175\nname\n"}) {
        for (std::size_t length = 1; length < record.size(); ++length) {
            const std::string torn = record.substr(0, length);
            std::filesystem::remove(path);
            {
                Store store{path};
                store.set("name", "satch");
            }
            const auto goodSize = std::filesystem::file_size(path);
            {
                std::ofstream out{path, std::ios::app};
                out << torn;
            }

            try {
                Store reopened{path};
                if (reopened.get("name") != "satch") {
                    std::cerr << "original key is wrong after torn record: " << torn << '\n';
                    return false;
                }
            } catch (const std::exception& error) {
                std::cerr << "store did not open after torn record: " << torn << "\n("
                          << error.what() << ")\n";
                return false;
            }
            if (std::filesystem::file_size(path) != goodSize) {
                std::cerr << "torn record was not removed: " << torn << '\n';
                return false;
            }
        }
    }

    return true;
}

static bool testCorruptRecords() {
    // Damage that a cut-off write can't explain must throw, not be trimmed away.
    for (const std::string corrupt :
         {"SE 4 5\nnameSammy\n", "SET x 5\nnameSammy\n", "hello", "SET -", "SET 4 -", "DELETE -",
          "SET +4 5\nnameSammy\n", "SET 4 +5\nnameSammy\n", "DELETE +4\nname\n",
          "SET 4 99 3025369414\nnameSam\nSET 4 5 1563483251\ncityParis\n",
          "SET 4 3 +3025369414\nnameSam\n",
          "SET 4 3\n3025369414\nnameSam\n",
          "SET 4 3 4294967296",
          "DELETE 4 +2957071175\nname\n",
          "SET 4 18446744073709551616",
          "DELETE 999999999999999999999999",
          "SET 4\n3 3025369414\nnameSam\n"}) {
        const std::string path{"store_corrupt_test.log"};
        {
            std::ofstream out{path};
            out << corrupt;
        }

        bool threw{false};
        try {
            Store store{path};
        } catch (const std::exception&) {
            threw = true;
        }
        if (!threw || std::filesystem::file_size(path) != corrupt.size()) {
            std::cerr << "corrupt log was accepted or modified: " << corrupt << '\n';
            return false;
        }
    }

    return true;
}

int main() {
    if (!testPersistence()) {
        return 1;
    }
    if (!testInvalidPath()) {
        return 1;
    }
    if (!testCrashRecovery()) {
        return 1;
    }
    if (!testCompaction()) {
        return 1;
    }
    if (!testTornRecords()) {
        return 1;
    }
    if (!testCorruptRecords()) {
        return 1;
    }

    return 0;
}
