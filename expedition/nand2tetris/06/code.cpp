#include "code.h"
#include <unordered_map>
#include <string>

std::string Code::dest(const std::string& mnemonic) {
    static const std::unordered_map<std::string, std::string> destTable = {
        {"",    "000"},
        {"M",   "001"},
        {"D",   "010"},
        {"MD",  "011"},
        {"A",   "100"},
        {"AM",  "101"},
        {"AD",  "110"},
        {"AMD", "111"}
    };

    auto it = destTable.find(mnemonic);
    if (it != destTable.end()) {
        return it->second;
    }
    return "000";
}

std::string Code::jump(const std::string& mnemonic) {
    static const std::unordered_map<std::string, std::string> jumpTable = {
        {"",    "000"},
        {"JGT", "001"},
        {"JEQ", "010"},
        {"JGE", "011"},
        {"JLT", "100"},
        {"JNE", "101"},
        {"JLE", "110"},
        {"JMP", "111"}
    };

    auto it = jumpTable.find(mnemonic);
    if (it != jumpTable.end()) {
        return it->second;
    }
    return "000";
}

std::string Code::comp(const std::string& mnemonic) {
    static const std::unordered_map<std::string, std::string> compTable = {
        // a=0 (Uses A register)
        {"0",   "0101010"},
        {"1",   "0111111"},
        {"-1",  "0111010"},
        {"D",   "0001100"},
        {"A",   "0011000"},
        {"!D",  "0001101"},
        {"!A",  "0011001"},
        {"-D",  "0001111"},
        {"-A",  "0011011"},
        {"D+1", "0011111"},
        {"A+1", "0011011"},
        {"D-1", "0001110"},
        {"A-1", "0011010"},
        {"D+A", "0000010"},
        {"D-A", "0010011"},
        {"A-D", "0000111"},
        {"D&A", "0000000"},
        {"D|A", "0010101"},

        // a=1 (Uses M register / RAM)
        {"M",   "1011000"},
        {"!M",  "1011001"},
        {"-M",  "1011011"},
        {"M+1", "1110111"},
        {"M-1", "1011010"},
        {"D+M", "1000010"},
        {"D-M", "1010011"},
        {"M-D", "1000111"},
        {"D&M", "1000000"},
        {"D|M", "1010101"}
    };

    auto it = compTable.find(mnemonic);
    if (it != compTable.end()) {
        return it->second;
    }
    return "0000000";
}
