// Code.h (Interface outline)
#pragma once
#include <string>
#include <unordered_map>

class Code {
public:
    static std::string dest(const std::string& mnemonic);
    static std::string comp(const std::string& mnemonic);
    static std::string jump(const std::string& mnemonic);
};
