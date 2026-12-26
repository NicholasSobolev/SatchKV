#include "store.hpp"

#include <exception>
#include <filesystem>
#include <iostream>
#include <string>

int main() {
    const std::string path{"store_test.log"};
    std::filesystem::remove(path);

    {
        Store store{path};
        store.set("name", "satch");
        store.set("city", "paris");
        store.remove("name");

        auto removed = store.get("name");
        if (removed) {
            std::cerr << "key still there right after remove: " << *removed << '\n';
            return 1;
        }
    }

    const auto sizeBefore = std::filesystem::file_size(path);
    // A second Store on the same log acts as a restart.
    Store store{path};
    const auto sizeAfter = std::filesystem::file_size(path);
    if (sizeBefore != sizeAfter) {
        std::cerr << "log size changed during restart: " << sizeBefore
                  << " -> " << sizeAfter << " bytes\n";
        return 1;
    }

    auto res = store.get("name");
    if (res) {
        std::cerr << "deleted key came back after restart: " << *res << '\n';
        return 1;
    }

    // Without this, a store that loaded nothing would also pass.
    auto kept = store.get("city");
    if (!kept) {
        std::cerr << "kept key is missing after restart\n";
        return 1;
    }
    if (*kept != "paris") {
        std::cerr << "kept key has the wrong value after restart: " << *kept << '\n';
        return 1;
    }

    // The folder doesn't exist, so opening the log must throw.
    try {
        Store badStore{"nope/x.log"};
        std::cerr << "no exception when the log could not be opened\n";
        return 1;
    } catch (const std::exception&) {
    }

    return 0;
}
