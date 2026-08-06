#include <iostream>
#include <fstream>
#include <bitset>
#include <string>
#include <cctype>

#include "Parser.h"
#include "Code.h"
#include "SymbolTable.h"

// Helper function to check if an A-instruction uses a direct number (e.g., "@123")
bool isNumber(const std::string& str) {
    if (str.empty()) return false;
    for (char c : str) {
        if (!std::isdigit(c)) return false;
    }
    return true;
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: ./assembler <filename.asm>" << std::endl;
        return 1;
    }

    std::string inputFile = argv[1];

    // Determine output .hack file name
    std::string outputFile = inputFile;
    size_t dotPos = outputFile.rfind('.');
    if (dotPos != std::string::npos) {
        outputFile = outputFile.substr(0, dotPos);
    }
    outputFile += ".hack";

    SymbolTable symbolTable;

    // ==========================================
    // PASS 1: Build Symbol Table for Labels (LABEL)
    // ==========================================
    {
        Parser pass1Parser(inputFile);
        int romAddress = 0;

        while (pass1Parser.hasMoreCommands()) {
            pass1Parser.advance();
            CommandType type = pass1Parser.commandType();

            if (type == CommandType::L_COMMAND) {
                // Label definition points to the next ROM instruction address
                symbolTable.addEntry(pass1Parser.symbol(), romAddress);
            } else if (type == CommandType::A_COMMAND || type == CommandType::C_COMMAND) {
                // Advance ROM address counter only for actual instructions
                romAddress++;
            }
        }
    }

    // ==========================================
    // PASS 2: Code Generation
    // ==========================================
    Parser pass2Parser(inputFile);
    std::ofstream outFile(outputFile);

    if (!outFile.is_open()) {
        std::cerr << "Error: Could not open output file " << outputFile << std::endl;
        return 1;
    }

    while (pass2Parser.hasMoreCommands()) {
        pass2Parser.advance();
        CommandType type = pass2Parser.commandType();

        if (type == CommandType::A_COMMAND) {
            std::string sym = pass2Parser.symbol();
            int address = 0;

            if (isNumber(sym)) {
                // Direct constant (e.g., @2)
                address = std::stoi(sym);
            } else if (symbolTable.contains(sym)) {
                // Predefined symbol (e.g., @R0) or Label (e.g., @LOOP)
                address = symbolTable.getAddress(sym);
            } else {
                // New user variable (e.g., @i) -> allocate in RAM starting at 16
                address = symbolTable.addOrGetVariable(sym);
            }

            // Output 16-bit binary line: '0' + 15 bits
            std::string binary = std::bitset<15>(address).to_string();
            outFile << "0" << binary << "\n";

        } else if (type == CommandType::C_COMMAND) {
            // Output 16-bit binary line: '111' + comp + dest + jump
            std::string compBits = Code::comp(pass2Parser.comp());
            std::string destBits = Code::dest(pass2Parser.dest());
            std::string jumpBits = Code::jump(pass2Parser.jump());

            outFile << "111" << compBits << destBits << jumpBits << "\n";
        }
        // L_COMMANDs generate no machine code
    }

    outFile.close();
    std::cout << "Successfully generated " << outputFile << std::endl;

    return 0;
}
