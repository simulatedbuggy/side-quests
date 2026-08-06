#include "Parser.h"
#include <iostream>
#include <algorithm>
#include <cctype>

Parser::Parser(const std::string& filename) {
	file_.open(filename);
	if (!file_.is_open()) {
		std::cerr << "Error: Could not open file" << filename << std::endl;
	}
}
bool Parser::hasMoreCommands() {
	return file_ >> std::ws && !file_.eof();
}
void Parser::advance() {
	std::string line;

	while (std::getline(file_, line)) {
		size_t commentPos = line.find("//");
		if (commentPos != std::string::npos) {
			line = line.substr(0, commentPos);
		}
		
		// stripping whitespace (spaces, tabs...)
		line.erase(std::remove_if(line.begin(),line.end(), ::isspace), line.end());

		// if line is not empty after cleaning, save it and stop!
		if (!line.empty()) {
			currentCommand_ = line;
			return;
		}
	}
}

CommandType Parser::commandType() const {
	if (currentCommand_.empty()) {
		return CommandType::INVALID;
	}

	if (currentCommand_[0] == '@') {
		return CommandType::A_COMMAND;
	}

	if (currentCommand_[0] == '(' && currentCommand_.back() == ')') {
		return CommandType::L_COMMAND;
	}

	return CommandType::C_COMMAND;
}


std::string Parser::symbol() const {
    // If it's @Xxx, strip the '@' (start at index 1)
    if (currentCommand_[0] == '@') {
        return currentCommand_.substr(1);
    }
    // If it's (Xxx), strip '(' and ')'
    if (currentCommand_[0] == '(' && currentCommand_.back() == ')') {
        return currentCommand_.substr(1, currentCommand_.length() - 2);
    }
    return "";
}

std::string Parser::dest() const {
	size_t eqPos = currentCommand_.find('=');
	if (eqPos != std::string::npos) {
		return currentCommand_.substr(0, eqPos);
	}
	return "";
}

std::string Parser::jump() const {
	size_t semiPos = currentCommand_.find(';');

	if (semiPos != std::string::npos) {
		return currentCommand_.substr(semiPos +1);
	}
	return "";
}

std::string Parser::comp() const {
	size_t eqPos = currentCommand_.find('=');
	size_t semiPos = currentCommand_.find(';');

	size_t start = (eqPos == std::string::npos) ? 0 : eqPos + 1;

	size_t length;
	if (semiPos == std::string::npos) {
		length = std::string::npos;
	} else {
		length = semiPos - start; 
	}
	
	return currentCommand_.substr(start, length);}

