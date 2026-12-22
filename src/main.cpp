#include "store.hpp"

#include <algorithm>
#include <cctype>
#include <iostream>
#include <sstream>
#include <string>

int main() {
    Store store{};
    while (true) {
        std::string input{};
        std::cout << "> ";
        if (!std::getline(std::cin, input)) { break; }

        std::istringstream iss{input};
        std::string command{};
        std::string key{};
        std::string value{};
        iss >> command >> key;
        std::getline(iss >> std::ws, value);

        const std::string originalCommand{command};
        std::transform(command.begin(), command.end(), command.begin(),
                       [](unsigned char c) { return static_cast<char>(std::toupper(c)); });

        if (command.empty()) { continue; }

        if (command == "SET") {
            if (key.empty() || value.empty()) {
                std::cerr << "usage: SET <key> <value>\n";
                continue;
            }
            
            store.set(key, value); 
            std::cout << "OK\n";
            
        } else if (command == "GET") {
            if (key.empty() || !value.empty()) {
                std::cerr << "usage: GET <key>\n";
                continue;
            }
            
            auto res = store.get(key);
            if (res) { std::cout << *res << '\n'; }
            else { std::cerr << "(not found)\n"; }

        } else if (command == "DELETE") {
            if (key.empty() || !value.empty()) {
                std::cerr << "usage: DELETE <key>\n";
                continue;
            }
            
            if (store.remove(key)) { std::cout << "OK\n"; }
            else { std::cerr << "(not found)\n"; }
            
        } else if (command == "EXIT") {
            break;
        }  
        else {
            std::cerr << "unknown command: " << originalCommand << '\n';
        }
    }

    return 0;
}
