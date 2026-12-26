#include "store.hpp"
#include "parser.hpp"

#include <ostream>
#include <string>

Store::Store (const std::string& path) : logFile{path, std::ios::app} {
    load(path);
};

void Store::load(const std::string& path) {
    std::ifstream input(path);
    std::string text{};
    while (std::getline(input, text)) {
        Line line = parseLine(text);
        if (line.command == "SET") {
            storage[line.key] = line.value;
        } else if (line.command == "DELETE") {
            storage.erase(line.key);
        } 
    }
}

void Store::set(const std::string& key, const std::string& value) {
    storage[key] = value;
    logFile << "SET " << key << " " << value << '\n' << std::flush;
}

std::optional<std::string> Store::get(const std::string& key) const {
    auto it = storage.find(key);
    if (it == storage.end()) {
        return std::nullopt;
    }
    
    return it->second;
}

bool Store::remove(const std::string& key) {
    if (storage.erase(key)) {
        logFile << "DELETE " << key << '\n' << std::flush;
        return true;
    }
    
    return false;
}
