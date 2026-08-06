// symbolTable.h
#pragma once
#include <string>
#include <unordered_map>

class SymbolTable {
private:
    std::unordered_map<std::string, int> table;
    int nextVarAddress= 16; // Variables start at RAM[16]

public:
    SymbolTable(); // Constructor populates predefined symbols
    void addEntry(const std::string& symbol, int address);
    bool contains(const std::string& symbol) const;
    int getAddress(const std::string& symbol) const;
    int addOrGetVariable(const std::string& symbol);
};
