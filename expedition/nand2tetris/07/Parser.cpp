#include <iostream>
#include <sstream>
#include <algorithm>
#include "Parser.h"

Parser::Parser(const std::string& filename) {
    file_.open(filename);
    if (!file_.is_open()) {
        std::cerr << "Error: Could not open file " << filename << std::endl;
    }
}

bool Parser::hasMoreCommands() {
    while (file_.good()) {
        int c = file_.peek();
        if (c == EOF) return false;
        if (!std::isspace(c)) return true;
        file_.get(); 
    }
    return false;
}

void Parser::advance() {
    std::string line;

    while (std::getline(file_, line)) {
        // 1. Strip comments
        size_t commentPos = line.find("//");
        if (commentPos != std::string::npos) {
            line = line.substr(0, commentPos);
        }

        // 2. Tokenize line
        std::stringstream ss(line);
        std::string word;

        if (!(ss >> word)) {
            continue; // Line was empty or contained only comments
        }

        // Reset state for new command
        arg1_val_ = "";
        arg2_val_ = 0;

       if (word == "push") {
    current_type_ = CommandType::C_PUSH;
    ss >> arg1_val_ >> arg2_val_;
	}
	else if (word == "pop") {
	    current_type_ = CommandType::C_POP;
	    ss >> arg1_val_ >> arg2_val_;
	}
	else if (word == "label") {
	    current_type_ = CommandType::C_LABEL;
	    ss >> arg1_val_;
	}
	else if (word == "goto") {
	    current_type_ = CommandType::C_GOTO;
	    ss >> arg1_val_;
	}
	else if (word == "if-goto") {
	    current_type_ = CommandType::C_IF;
	    ss >> arg1_val_;
	}
	else if (word == "function") {
	    current_type_ = CommandType::C_FUNCTION;
	    ss >> arg1_val_ >> arg2_val_;
	}
	else if (word == "call") {
	    current_type_ = CommandType::C_CALL;
	    ss >> arg1_val_ >> arg2_val_;
	}
	else if (word == "return") {
	    current_type_ = CommandType::C_RETURN;
	}
	else {
	    current_type_ = CommandType::C_ARITHMETIC;
	    arg1_val_ = word;
	} 

        return;     }
}

// Getter implementations
CommandType Parser::commandType() const {
    return current_type_;
}

std::string Parser::arg1() const {
    return arg1_val_;
}

int Parser::arg2() const {
    return arg2_val_;
}
