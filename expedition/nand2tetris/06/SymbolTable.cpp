#include "SymbolTable.h"

SymbolTable::SymbolTable() {
	for (int i = 0; i <= 15; ++i) {
		table["R" + std::to_string(i)] = i;
	}

	table["SP"]     = 0;
	table["LCL"]    = 1;
	table["ARG"]    = 2;
	table["THIS"]   = 3;
	table["THAT"]   = 4;
	table["SCREEN"] = 16384;
	table["KBD"]    = 24576;
}

void SymbolTable::addEntry(const std::string& symbol, int address) {
  table[symbol] = address;
}

bool SymbolTable::contains(const std::string& symbol) const {
  return table.find(symbol) != table.end();
}

int SymbolTable::getAddress(const std::string& symbol) const {
  auto it = table.find(symbol);
  if (it != table.end()) {
    return it->second;
  }
  return -1;
}

int SymbolTable::addOrGetVariable(const std::string& symbol) {
    if (!contains(symbol)) {
        addEntry(symbol, nextVarAddress++);
    }
    return getAddress(symbol);
}
