#include "SymbolTable.h"

SymbolTable::SymbolTable() {
    index_counts_[SymbolKind::STATIC] = 0;
    index_counts_[SymbolKind::FIELD] = 0;
    index_counts_[SymbolKind::ARG] = 0;
    index_counts_[SymbolKind::VAR] = 0;
}

void SymbolTable::startSubroutine() {
    // Clear subroutine-specific bindings
    subroutine_scope_.clear();

    // Reset subroutine index counters
    index_counts_[SymbolKind::ARG] = 0;
    index_counts_[SymbolKind::VAR] = 0;
}

void SymbolTable::define(const std::string& name, const std::string& type, SymbolKind kind) {
    int index = index_counts_[kind]++;
    Symbol symbol{type, kind, index};

    if (kind == SymbolKind::STATIC || kind == SymbolKind::FIELD) {
        class_scope_[name] = symbol;
    } else if (kind == SymbolKind::ARG || kind == SymbolKind::VAR) {
        subroutine_scope_[name] = symbol;
    }
}

int SymbolTable::varCount(SymbolKind kind) const {
    auto it = index_counts_.find(kind);
    return (it != index_counts_.end()) ? it->second : 0;
}

SymbolKind SymbolTable::kindOf(const std::string& name) const {
    // Subroutine scope takes precedence over class scope
    auto sub_it = subroutine_scope_.find(name);
    if (sub_it != subroutine_scope_.end()) {
        return sub_it->second.kind;
    }

    auto class_it = class_scope_.find(name);
    if (class_it != class_scope_.end()) {
        return class_it->second.kind;
    }

    return SymbolKind::NONE;
}

std::string SymbolTable::typeOf(const std::string& name) const {
    auto sub_it = subroutine_scope_.find(name);
    if (sub_it != subroutine_scope_.end()) {
        return sub_it->second.type;
    }

    auto class_it = class_scope_.find(name);
    if (class_it != class_scope_.end()) {
        return class_it->second.type;
    }

    return "";
}

int SymbolTable::indexOf(const std::string& name) const {
    auto sub_it = subroutine_scope_.find(name);
    if (sub_it != subroutine_scope_.end()) {
        return sub_it->second.index;
    }

    auto class_it = class_scope_.find(name);
    if (class_it != class_scope_.end()) {
        return class_it->second.index;
    }

    return -1;
}
