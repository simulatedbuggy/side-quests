#include <iostream>
#include <fstream>
#include <string>
#include "JackTokenizer.h"

std::string escapeXML(char symbol) {
    switch (symbol) {
        case '<': return "&lt;";
        case '>': return "&gt;";
        case '"': return "&quot;";
        case '&': return "&amp;";
        default:  return std::string(1, symbol);
    }
}

std::string keywordToString(KeyWord kw) {
    switch (kw) {
        case KeyWord::CLASS:       return "class";
        case KeyWord::METHOD:      return "method";
        case KeyWord::FUNCTION:    return "function";
        case KeyWord::CONSTRUCTOR: return "constructor";
        case KeyWord::INT:         return "int";
        case KeyWord::BOOLEAN:     return "boolean";
        case KeyWord::CHAR:        return "char";
        case KeyWord::VOID:        return "void";
        case KeyWord::VAR:         return "var";
        case KeyWord::STATIC:      return "static";
        case KeyWord::FIELD:       return "field";
        case KeyWord::LET:         return "let";
        case KeyWord::DO:          return "do";
        case KeyWord::IF:          return "if";
        case KeyWord::ELSE:        return "else";
        case KeyWord::WHILE:       return "while";
        case KeyWord::RETURN:      return "return";
        case KeyWord::TRUE:        return "true";
        case KeyWord::FALSE:       return "false";
        case KeyWord::NULL_VAL:    return "null";
        case KeyWord::THIS:        return "this";
        default:                   return "";
    }
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <input.jack>" << std::endl;
        return 1;
    }

    std::string filename = argv[1];
    JackTokenizer tokenizer(filename);

    std::cout << "<tokens>" << std::endl;

    while (tokenizer.hasMoreTokens()) {
        tokenizer.advance();

        switch (tokenizer.tokenType()) {
            case TokenType::KEYWORD:
                std::cout << "<keyword> " << keywordToString(tokenizer.keyWord()) << " </keyword>" << std::endl;
                break;
            case TokenType::SYMBOL:
                std::cout << "<symbol> " << escapeXML(tokenizer.symbol()) << " </symbol>" << std::endl;
                break;
            case TokenType::IDENTIFIER:
                std::cout << "<identifier> " << tokenizer.identifier() << " </identifier>" << std::endl;
                break;
            case TokenType::INT_CONST:
                std::cout << "<integerConstant> " << tokenizer.intVal() << " </integerConstant>" << std::endl;
                break;
            case TokenType::STRING_CONST:
                std::cout << "<stringConstant> " << tokenizer.stringVal() << " </stringConstant>" << std::endl;
                break;
            default:
                break;
        }
    }

    std::cout << "</tokens>" << std::endl;
    return 0;
}
