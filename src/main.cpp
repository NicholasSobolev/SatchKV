#include <algorithm>
#include <cctype>
#include <iostream>
#include <sstream>
#include <string>

int main() {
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

        if (command == "EXIT") {
            break;
        } else if (command == "SET") {
            if (key.empty() || value.empty()) {
                std::cerr << "usage: SET <key> <value>\n";
                continue;
            }

            std::cout << "command: " << command
                      << ", key: " << key
                      << ", value: " << value << '\n';
        } else if (command == "GET" || command == "DELETE") {
            if (key.empty() || !value.empty()) {
                std::cerr << "usage: " << command << " <key>\n";
                continue;
            }

            std::cout << "command: " << command
                      << ", key: " << key << '\n';
        } else {
            std::cerr << "unknown command: " << originalCommand << '\n';
        }
    }

    return 0;
}
