#include <iostream>
#include <iomanip>
#include "Parser.h"

// Helper function to print enum names cleanly
std::string commandTypeToString(CommandType type) {
    switch (type) {
        case CommandType::C_ARITHMETIC: return "C_ARITHMETIC";
        case CommandType::C_PUSH:       return "C_PUSH";
        case CommandType::C_POP:        return "C_POP";
        case CommandType::C_LABEL:      return "C_LABEL";
        case CommandType::C_GOTO:       return "C_GOTO";
        case CommandType::C_IF:         return "C_IF";
        case CommandType::C_FUNCTION:   return "C_FUNCTION";
        case CommandType::C_RETURN:     return "C_RETURN";
        case CommandType::C_CALL:       return "C_CALL";
        default:                        return "C_UNKNOWN";
    }
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: ./parser_test <path_to_file.vm>\n";
        return 1;
    }

    std::string filename = argv[1];
    Parser parser(filename);

    std::cout << "========================================================\n";
    std::cout << " TESTING PARSER ON FILE: " << filename << "\n";
    std::cout << "========================================================\n";
    std::cout << std::left
              << std::setw(18) << "COMMAND TYPE"
              << std::setw(20) << "ARG1"
              << std::setw(10) << "ARG2" << "\n";
    std::cout << "--------------------------------------------------------\n";

    int commandCount = 0;

    while (parser.hasMoreCommands()) {
        parser.advance();
        commandCount++;

        std::cout << std::left
                  << std::setw(18) << commandTypeToString(parser.commandType())
                  << std::setw(20) << parser.arg1()
                  << std::setw(10) << parser.arg2() << "\n";
    }

    std::cout << "--------------------------------------------------------\n";
    std::cout << "Total VM Commands Processed: " << commandCount << "\n";

    return 0;
}
