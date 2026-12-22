#include "store.hpp"

#include <algorithm>
#include <cctype>
#include <iostream>
#include <sstream>
#include <string>

struct Line { 
    std::string originalCommand{};
    std::string command{};
    std::string key{};
    std::string value{};
};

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

int main() {
    Store store{};
    while (true) {
        std::string input{};
        std::cout << "> ";
        if (!std::getline(std::cin, input)) { break; }
        Line line {parseLine(input)};

        if (line.command.empty()) { continue; }

        if (line.command == "SET") {
            if (line.key.empty() || line.value.empty()) {
                std::cerr << "usage: SET <key> <value>\n";
                continue;
            }
            
            store.set(line.key, line.value); 
            std::cout << "OK\n";
            
        } else if (line.command == "GET") {
            if (line.key.empty() || !line.value.empty()) {
                std::cerr << "usage: GET <key>\n";
                continue;
            }
            
            auto res = store.get(line.key);
            if (res) { std::cout << *res << '\n'; }
            else { std::cerr << "(not found)\n"; }

        } else if (line.command == "DELETE") {
            if (line.key.empty() || !line.value.empty()) {
                std::cerr << "usage: DELETE <key>\n";
                continue;
            }
            
            if (store.remove(line.key)) { std::cout << "OK\n"; }
            else { std::cerr << "(not found)\n"; }
            
        } else if (line.command == "EXIT") {
            break;
        }  
        else {
            std::cerr << "unknown command: " << line.originalCommand << '\n';
        }
    }

    return 0;
}
