#pragma once

#include <string>
#include <unordered_map>

// Kinds of variables in Jack
enum class SymbolKind {
    STATIC,  // Class scope  -> VM segment 'static'
    FIELD,   // Class scope  -> VM segment 'this'
    ARG,     // Local scope  -> VM segment 'argument'
    VAR,     // Local scope  -> VM segment 'local'
    NONE     // Returned when an identifier is not found
};

struct Symbol {
    std::string type;
    SymbolKind kind;
    int index;
};

class SymbolTable {
public:
    SymbolTable();

    // Resets the subroutine-level symbol table (called at start of function/method/constructor)
    void startSubroutine();

    // Defines a new identifier with a name, type, and kind. Assigns it an index.
    void define(const std::string& name, const std::string& type, SymbolKind kind);

    // Returns the number of variables of the given kind defined in the current scope
    int varCount(SymbolKind kind) const;

    // Lookups (checks Subroutine scope first, then Class scope)
    SymbolKind kindOf(const std::string& name) const;
    std::string typeOf(const std::string& name) const;
    int indexOf(const std::string& name) const;

private:
    std::unordered_map<std::string, Symbol> class_scope_;
    std::unordered_map<std::string, Symbol> subroutine_scope_;

    std::unordered_map<SymbolKind, int> index_counts_;
};
