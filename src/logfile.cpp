#include <fcntl.h>
#include <stdexcept>
#include <unistd.h>
#include <cerrno>
#include <utility>
#include <filesystem>

#include "logfile.hpp"

void syncParentDirectory(const std::string& path) {
    auto parent = std::filesystem::path(path).parent_path();
    if (parent.empty()) { parent = "."; }

    int dirFd = open(parent.c_str(), O_RDONLY | O_DIRECTORY);
    if (dirFd == -1) { throw std::runtime_error("Failed to open file: " + path); }

    while (::fsync(dirFd) == -1) {
        if (errno == EINTR) { continue; }
        close(dirFd);
        throw std::runtime_error("Failed to sync.");
    }

    close(dirFd);
}

LogFile::LogFile(const std::string& path, Mode mode) {
    int flags = O_WRONLY | O_CREAT | O_APPEND;
    if (mode == Mode::Truncate) { flags |= O_TRUNC; }

    fd = open(path.c_str(), flags, 0644);

    if (fd == -1) { throw std::runtime_error("Failed to open file: " + path); }
}
LogFile::~LogFile() {
    if (fd != -1) { close(fd); }
}
LogFile& LogFile::operator=(LogFile&& other)
noexcept {
    if (this != &other) {
        if (fd != -1) { close(fd); }
        fd = std::exchange(other.fd, -1);
    }

    return *this;
}
LogFile::LogFile(LogFile&& other) noexcept
    : fd(std::exchange(other.fd, -1)) {};

void LogFile::writeAll(std::string_view data) {
    std::size_t written{0};

    while (written < data.size()) {
        const ssize_t res = ::write(fd, data.data() + written, data.size() - written);
        if (res == -1) {
            if (errno == EINTR) { continue; }
            throw std::runtime_error("Failed to write to log");
        }
        if (res == 0) { throw std::runtime_error("Write made no progress."); }

        written += static_cast<std::size_t>(res);
    }
}

void LogFile::sync() {
    while (::fsync(fd) == -1) {
        if (errno == EINTR) { continue; }
        throw std::runtime_error("Failed to sync.");
    }
}
