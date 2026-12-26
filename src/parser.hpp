#pragma once

#include<string>

struct Line { 
    std::string originalCommand{};
    std::string command{};
    std::string key{};
    std::string value{};
};

Line parseLine(const std::string& input);
