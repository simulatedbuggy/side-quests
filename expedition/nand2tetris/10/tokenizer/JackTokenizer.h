#pragma once

#include <string>
#include <fstream>

enum class TokenType {
    KEYWORD,
    SYMBOL,
    IDENTIFIER,
    INT_CONST,
    STRING_CONST,
    UNKNOWN
};

enum class KeyWord {
    CLASS,
    METHOD,
    FUNCTION,
    CONSTRUCTOR,
    INT,
    BOOLEAN,
    CHAR,
    VOID,
    VAR,
    STATIC,
    FIELD,
    LET,
    DO,
    IF,
    ELSE,
    WHILE,
    RETURN,
    TRUE,
    FALSE,
    NULL_VAL,
    THIS
};

class JackTokenizer {
public:
    explicit JackTokenizer(const std::string& filename);

    bool hasMoreTokens();
    void advance();

    TokenType tokenType() const;
    KeyWord keyWord() const;

    char symbol() const;
    std::string identifier() const;
    int intVal() const;
    std::string stringVal() const;

private:
    std::ifstream file_;
    std::string current_token_;
    TokenType current_type_{TokenType::UNKNOWN};
    KeyWord current_keyword_;

    void skipWhitespaceAndComments();
};
