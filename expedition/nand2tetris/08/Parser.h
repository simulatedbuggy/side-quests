#pragma once

#include <string>
#include <fstream>

// Expanded enum to cover Project 7 and Project 8 commands
enum class CommandType {
    C_ARITHMETIC,
    C_PUSH,
    C_POP,
    C_LABEL,
    C_GOTO,
    C_IF,
    C_FUNCTION,
    C_RETURN,
    C_CALL,
    C_UNKNOWN
};

class Parser {
public:
    explicit Parser(const std::string& filename);
    
    bool hasMoreCommands();
    void advance();
    
    CommandType commandType() const;
    std::string arg1() const;
    int arg2() const;

private:
    std::ifstream file_;

    CommandType current_type_{CommandType::C_UNKNOWN};
    std::string arg1_val_{""};
    int arg2_val_{0};

    // Helper to strip comments and trim inline whitespace if needed
    std::string cleanLine(const std::string& line);
};
