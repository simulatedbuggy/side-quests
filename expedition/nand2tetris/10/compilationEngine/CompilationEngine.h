#pragma once

#include "JackTokenizer.h"
#include <fstream>
#include <string>

class CompilationEngine {
public:
    // Opens input tokenizer and output XML file stream
    CompilationEngine(JackTokenizer& tokenizer, const std::string& outputFile);
    ~CompilationEngine();

    // Top-level entry point
    void compileClass();

    // Grammar rule methods
    void compileClassVarDec();
    void compileSubroutine();
    void compileParameterList();
    void compileVarDec();
    void compileStatements();
    void compileDo();
    void compileLet();
    void compileWhile();
    void compileReturn();
    void compileIf();
    void compileExpression();
    void compileTerm();
    void compileExpressionList();

private:
    JackTokenizer& tokenizer_;
    std::ofstream output_;
    int indent_level_{0};

    // Helper functions for XML emission and token consumption
    void writeOpenTag(const std::string& tag);
    void writeCloseTag(const std::string& tag);
    void writeCurrentToken();
    void process(const std::string& expectedToken);
    void processType();
    
    std::string indent() const;
    std::string escapeXml(char c) const;
};
