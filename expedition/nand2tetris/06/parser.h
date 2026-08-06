// Parser.h (Interface outline)
#pragma once
#include <string>
#include <fstream>

enum class CommandType { A_COMMAND, C_COMMAND, L_COMMAND, INVALID };

class Parser {
public:
    explicit Parser(const std::string& filename);
    bool hasMoreCommands();
    void advance();
    CommandType commandType() const;
    std::string symbol() const; // For @X or (X)
    std::string dest() const;   // For dest=comp;jump
    std::string comp() const;
    std::string jump() const;

private:
    std::ifstream file_;
    std::string currentCommand_;
};
