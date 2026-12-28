#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>

#include "logfile.hpp"

class Store {
public:
    explicit Store(const std::string& path);

    void set(const std::string& key, const std::string& value);
    std::optional<std::string> get(const std::string& key) const;
    bool remove(const std::string& key);

    void compact();

private:
    std::unordered_map<std::string, std::string> storage{};
    std::string logPath;
    LogFile logFile;

    void load();
    void appendRecord(std::string_view header, std::string_view key, std::string_view value = {});
    bool writeFailed{false};
};
