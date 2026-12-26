#include "store.hpp"
#include "parser.hpp"

#include <ostream>
#include <string>
#include <stdexcept>

Store::Store (const std::string& path) : logFile{path, std::ios::app} {
    if (!logFile) {
        throw std::runtime_error("Failed to open log: " + path);
    }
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
    logFile << "SET " << key << " " << value << '\n' << std::flush;
    if (!logFile) {
        throw std::runtime_error("Failed to write to log.");
    }
    storage[key] = value;
}

std::optional<std::string> Store::get(const std::string& key) const {
    auto it = storage.find(key);
    if (it == storage.end()) {
        return std::nullopt;
    }
    
    return it->second;
}

bool Store::remove(const std::string& key) {
    if (storage.contains(key)) {
        logFile << "DELETE " << key << '\n' << std::flush;
        if (!logFile) {
            throw std::runtime_error("Failed to write to log."); 
        }
        
        storage.erase(key);
        return true;
    }
    
    return false;
}
