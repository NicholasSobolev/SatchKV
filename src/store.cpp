#include "store.hpp"

#include <string>

void Store::set (const std::string& key, const std::string& value) {
    storage[key] = value;
}

std::optional<std::string> Store::get (const std::string& key) const {
    auto it = storage.find(key);
    if (it == storage.end()) {
        return std::nullopt;
    }
    
    return it->second;
}

bool Store::remove (const std::string& key) {
    return storage.erase(key);
}
