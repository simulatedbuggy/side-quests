#pragma once

#include <string>
#include <memory>
#include "JackTokenizer.h"
#include "SymbolTable.h"
#include "VMWriter.h"

class CompilationEngine {
public:
    CompilationEngine(const std::string& input_file, const std::string& output_file);

    // Entry point for compilation
    void compileClass();

private:
    JackTokenizer tokenizer_;
    SymbolTable symbol_table_;
    VMWriter vm_writer_;

    std::string current_class_name_;
    int label_index_{0}; // Counter for generating unique labels (if/while)

    // Structural compilation methods
    void compileClassVarDec();
    void compileSubroutine();
    void compileParameterList(bool is_method);
    void compileVarDec();

    // Statement compilation methods
    void compileStatements();
    void compileDo();
    void compileLet();
    void compileWhile();
    void compileReturn();
    void compileIf();

    // Expression compilation methods
    void compileExpression();
    void compileTerm();
    int compileExpressionList();

    // Utility / Helper methods
    void process(const std::string& expected_symbol);
    void process(TokenType expected_type);
    void processKeyword(KeyWord expected_keyword);
    
    std::string generateLabel(const std::string& prefix);
    Segment kindToSegment(SymbolKind kind) const;
};
