#pragma once

#include <string>
#include <string_view>


void syncParentDirectory(const std::string& path);

class LogFile {
public:
    enum class Mode {
        Append,
        Truncate
    };
    explicit LogFile(const std::string& path, Mode mode = Mode::Append);
    ~LogFile();

    LogFile(const LogFile&) = delete;
    LogFile& operator=(const LogFile&) = delete;
    LogFile& operator=(LogFile&& other) noexcept;
    LogFile(LogFile&& other) noexcept;

    void writeAll(std::string_view data);
    void sync();

private:
    int fd{-1};
};
