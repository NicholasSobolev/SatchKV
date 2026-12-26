#include "parser.hpp"

#include <algorithm>
#include <cctype>
#include <sstream>

Line parseLine(const std::string& input) {
    Line line{};
    std::istringstream iss{input};
    iss >> line.command >> line.key;
    std::getline(iss >> std::ws, line.value);
    
    line.originalCommand = line.command;
    std::transform(line.command.begin(), line.command.end(), line.command.begin(),
                   [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    return line;
}
