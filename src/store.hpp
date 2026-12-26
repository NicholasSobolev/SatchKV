#pragma once
#include <unordered_map>
#include <string>
#include <optional>
#include <fstream>

class Store {
public:
    explicit Store(const std::string& path);

    void set(const std::string& key, const std::string& value);
    std::optional<std::string> get(const std::string& key) const;
    bool remove(const std::string& key);
    
private:
    std::unordered_map<std::string, std::string> storage{};
    std::ofstream logFile;
    void load(const std::string& path);
};
