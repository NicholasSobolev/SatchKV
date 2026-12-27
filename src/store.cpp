#include "store.hpp"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <istream>
#include <limits>
#include <ostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>

#include <zlib.h>

constexpr std::size_t maxKeySize{1024};          // 1 KiB
constexpr std::size_t maxValueSize{1024 * 1024}; // 1 MiB

static std::uint32_t checksum(std::string_view data) {
    const auto* bytes = reinterpret_cast<const Bytef*>(data.data());
    return static_cast<std::uint32_t>(crc32_z(0, bytes, data.size()));
}

static std::string setHeader(std::size_t keySize, std::size_t valueSize) {
    return "SET " + std::to_string(keySize) + " " + std::to_string(valueSize);
}

static std::string deleteHeader(std::size_t keySize) {
    return "DELETE " + std::to_string(keySize);
}

// Return false for a field cut short by EOF. Malformed fields throw.
template <typename T>
static bool readUnsigned(std::istream& input, T& result, char delimiter,
                         const std::string& logPath) {
    constexpr auto max = std::numeric_limits<T>::max();
    bool hasDigits{false};
    result = 0;

    while (input.peek() >= '0' && input.peek() <= '9') {
        const auto digit = static_cast<T>(input.get() - '0');
        hasDigits = true;

        if (result > (max - digit) / 10) {
            throw std::runtime_error("Unsigned integer overflow: " + logPath);
        }
        result = result * 10 + digit;
    }

    if (input.eof()) {
        return false;
    }
    if (!hasDigits) {
        throw std::runtime_error("Expected unsigned integer: " + logPath);
    }
    if (input.get() != delimiter) {
        throw std::runtime_error("Invalid numeric delimiter: " + logPath);
    }

    return true;
}

Store::Store(const std::string& path) : logPath(path), logFile{path, std::ios::app} {
    if (!logFile) {
        throw std::runtime_error("Failed to open log: " + path);
    }
    load();
}

void Store::load() {
    std::ifstream input(logPath);
    if (!input) {
        throw std::runtime_error("Failed to read log: " + logPath);
    }
    std::string command{};

    // Reaching the end of the file inside a record means its write was cut off,
    // so stop there and trim it below. Any other bad data is corruption and throws.
    std::streampos lastGoodPos{0};
    while (input >> command) {
        if (command == "SET" || command == "DELETE") {
            if (input.get() != ' ') {
                if (input.eof()) {
                    break;
                }
                throw std::runtime_error("Invalid command separator: " + logPath);
            }
        }

        if (command == "SET") {
            std::size_t keySize{};
            std::size_t valueSize{};

            if (!readUnsigned(input, keySize, ' ', logPath)) {
                break;
            }
            if (!readUnsigned(input, valueSize, ' ', logPath)) {
                break;
            }

            std::uint32_t storedChecksum{};
            if (!readUnsigned(input, storedChecksum, '\n', logPath)) {
                break;
            }

            if (keySize > maxKeySize || valueSize > maxValueSize) {
                throw std::runtime_error("SET record exceeds size limit: " + logPath);
            }

            const auto header = setHeader(keySize, valueSize);
            if (checksum(header) != storedChecksum) {
                throw std::runtime_error("Checksum mismatch: " + logPath);
            }

            std::string key(keySize, '\0');
            input.read(key.data(), static_cast<std::streamsize>(keySize));

            std::string value(valueSize, '\0');
            input.read(value.data(), static_cast<std::streamsize>(valueSize));

            if (!input || input.get() != '\n') {
                break;
            }
            storage[key] = value;
        } else if (command == "DELETE") {
            std::size_t keySize{};

            if (!readUnsigned(input, keySize, ' ', logPath)) {
                break;
            }

            std::uint32_t storedChecksum{};
            if (!readUnsigned(input, storedChecksum, '\n', logPath)) {
                break;
            }

            if (keySize > maxKeySize) {
                throw std::runtime_error("DELETE record exceeds size limit: " + logPath);
            }

            const auto header = deleteHeader(keySize);
            if (checksum(header) != storedChecksum) {
                throw std::runtime_error("Checksum mismatch: " + logPath);
            }

            std::string key(keySize, '\0');
            input.read(key.data(), static_cast<std::streamsize>(keySize));

            if (!input || input.get() != '\n') {
                break;
            }
            storage.erase(key);
        } else {
            // A command cut off by the end of the file is an incomplete write.
            const bool isPartial = std::string{"SET"}.starts_with(command) ||
                                   std::string{"DELETE"}.starts_with(command);
            if (input.eof() && isPartial) {
                break;
            }
            throw std::runtime_error("Unknown log command: " + command);
        }

        lastGoodPos = input.tellg();
    }

    if (input.bad() || !input.eof()) {
        throw std::runtime_error("Failed to read log: " + logPath);
    }
    input.close();

    if (std::filesystem::file_size(logPath) > static_cast<std::uintmax_t>(lastGoodPos)) {
        std::filesystem::resize_file(logPath, static_cast<std::uintmax_t>(lastGoodPos));
    }
}

void Store::appendRecord(std::string_view header, std::string_view key, std::string_view value) {
    if (!logFile.is_open()) {
        throw std::runtime_error("Log is closed: " + logPath);
    }

    const auto originalSize = std::filesystem::file_size(logPath);
    logFile << header << " " << checksum(header) << '\n';
    logFile << key << value << '\n' << std::flush;
    if (logFile) {
        return;
    }

    // Closing can retry buffered bytes, so finish it before rolling back the append.
    logFile.close();
    std::error_code error;
    std::filesystem::resize_file(logPath, originalSize, error);
    if (error) {
        throw std::runtime_error("Failed to write and roll back log: " + logPath + ": " +
                                 error.message());
    }
    throw std::runtime_error("Failed to write to log: " + logPath);
}

void Store::set(const std::string& key, const std::string& value) {
    if (key.size() > maxKeySize || value.size() > maxValueSize) {
        throw std::invalid_argument("Key or value exceeds size limit");
    }
    appendRecord(setHeader(key.size(), value.size()), key, value);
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
    if (!storage.contains(key)) {
        return false;
    }

    appendRecord(deleteHeader(key.size()), key);
    storage.erase(key);
    return true;
}

void Store::compact() {
    const std::string tempPath{logPath + ".tmp"};

    std::ofstream tempFile{tempPath};
    if (!tempFile) {
        throw std::runtime_error("Failed to open temp file: " + tempPath);
    }
    for (const auto& [key, value] : storage) {
        const auto header = setHeader(key.size(), value.size());
        tempFile << header << " " << checksum(header) << '\n';
        tempFile << key << value << '\n';
    }

    tempFile.flush();
    tempFile.close();
    if (!tempFile) {
        throw std::runtime_error("Failed to write or close temp file: " + tempPath);
    }

    std::filesystem::rename(tempPath, logPath);
    logFile.close();
    logFile.open(logPath, std::ios::app);
    if (!logFile) {
        throw std::runtime_error("Failed to open log file: " + logPath);
    }
}
