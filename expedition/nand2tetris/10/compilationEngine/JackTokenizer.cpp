#include "JackTokenizer.h"
#include <iostream>
#include <cctype>
#include <unordered_map>

static const std::unordered_map<std::string, KeyWord> KEYWORD_MAP = {
    {"class", KeyWord::CLASS},       {"method", KeyWord::METHOD},
    {"function", KeyWord::FUNCTION}, {"constructor", KeyWord::CONSTRUCTOR},
    {"int", KeyWord::INT},           {"boolean", KeyWord::BOOLEAN},
    {"char", KeyWord::CHAR},         {"void", KeyWord::VOID},
    {"var", KeyWord::VAR},           {"static", KeyWord::STATIC},
    {"field", KeyWord::FIELD},       {"let", KeyWord::LET},
    {"do", KeyWord::DO},             {"if", KeyWord::IF},
    {"else", KeyWord::ELSE},         {"while", KeyWord::WHILE},
    {"return", KeyWord::RETURN},     {"true", KeyWord::TRUE},
    {"false", KeyWord::FALSE},       {"null", KeyWord::NULL_VAL},
    {"this", KeyWord::THIS}
};

JackTokenizer::JackTokenizer(const std::string& filename) : file_(filename) {
    if (!file_.is_open()) {
        std::cerr << "ERROR: could not open file " << filename << std::endl;
    }
}

bool JackTokenizer::hasMoreTokens() {
    if (!file_.is_open()) return false;
    skipWhitespaceAndComments();
    return file_.peek() != EOF;
}
void JackTokenizer::skipWhitespaceAndComments() {
    while (file_.good()) {
        int c = file_.peek();
        if (c == EOF) break;

        if (std::isspace(c)) {
            file_.get();
            continue;
        }

        if (c == '/') {
            file_.get(); // consume '/'
            int next = file_.peek();

            if (next == '/') {
                // Line comment: consume until '\n' or EOF
                file_.get();
                std::string line;
                std::getline(file_, line);
            } else if (next == '*') {
                // Block comment (/** or /*)
                file_.get(); // consume '*'
                char prev = 0, curr = 0;
                while (file_.get(curr)) {
                    if (prev == '*' && curr == '/') break;
                    prev = curr;
                }
            } else {
                // It was just the division operator '/'! Put it back safely before parsing token.
                file_.unget();
                break;
            }
        } else {
            break;
        }
    }
}

void JackTokenizer::advance() {
    skipWhitespaceAndComments();

    int firstChar = file_.get();
    if (firstChar == EOF) return;

    char c = static_cast<char>(firstChar);
    current_token_ = "";

    // Case A: Symbols
    std::string symbols = "{}()[].,;+-*/&|<>=~";
    if (symbols.find(c) != std::string::npos) {
        current_token_ += c;
        current_type_ = TokenType::SYMBOL;
        return;
    }

    // Case B: String Constants
    if (c == '"') {
        char strChar;
        while (file_.get(strChar) && strChar != '"') {
            current_token_ += strChar;
        }
        current_type_ = TokenType::STRING_CONST;
        return;
    }

    // Case C: Integer Constants
    if (std::isdigit(c)) {
        current_token_ += c;
        while (std::isdigit(file_.peek())) {
            current_token_ += static_cast<char>(file_.get());
        }
        current_type_ = TokenType::INT_CONST;
        return;
    }

    // Case D: Keywords or Identifiers
    if (std::isalpha(c) || c == '_') {
        current_token_ += c;
        while (std::isalnum(file_.peek()) || file_.peek() == '_') {
            current_token_ += static_cast<char>(file_.get());
        }

        auto it = KEYWORD_MAP.find(current_token_);
        if (it != KEYWORD_MAP.end()) {
            current_type_ = TokenType::KEYWORD;
            current_keyword_ = it->second;
        } else {
            current_type_ = TokenType::IDENTIFIER;
        }
        return;
    }

    current_type_ = TokenType::UNKNOWN;
}

// Accessor methods
TokenType JackTokenizer::tokenType() const { return current_type_; }
KeyWord JackTokenizer::keyWord() const { return current_keyword_; }
char JackTokenizer::symbol() const { return current_token_[0]; }
std::string JackTokenizer::identifier() const { return current_token_; }
int JackTokenizer::intVal() const { return std::stoi(current_token_); }
std::string JackTokenizer::stringVal() const { return current_token_; }
