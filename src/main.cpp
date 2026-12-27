#include "store.hpp"
#include "parser.hpp"

#include <iostream>
#include <stdexcept>
#include <string>
#include <exception>


int main() {
    try { 
        Store store{"satchkv.log"};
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
                
                try {
                    store.set(line.key, line.value);
                    std::cout << "OK\n";
                } catch (const std::invalid_argument& err) {
                    std::cerr << err.what() << '\n';
                }
                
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
    } catch (const std::exception& err) {
        std::cerr << err.what() << '\n';
        return 1;
    }

    return 0;
}
