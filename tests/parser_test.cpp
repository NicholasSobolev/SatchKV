#include "parser.hpp"

#include <iostream>

int main() {
    const Line basic = parseLine("SET name Nick");
    if (basic.command != "SET" || basic.key != "name" || basic.value != "Nick") {
        std::cerr << "SET name Nick parsed as: [" << basic.command << "] ["
                  << basic.key << "] [" << basic.value << "]\n";
        return 1;
    }

    const Line lower = parseLine("set name Nick");
    if (lower.command != "SET") {
        std::cerr << "lowercase set was not uppercased: [" << lower.command << "]\n";
        return 1;
    }

    const Line spaces = parseLine("SET bio hello big world");
    if (spaces.value != "hello big world") {
        std::cerr << "value with spaces parsed as: [" << spaces.value << "]\n";
        return 1;
    }

    const Line empty = parseLine("");
    if (!empty.command.empty()) {
        std::cerr << "empty line gave a command: [" << empty.command << "]\n";
        return 1;
    }

    return 0;
}
