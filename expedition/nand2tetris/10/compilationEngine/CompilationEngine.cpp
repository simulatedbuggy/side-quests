#include "CompilationEngine.h"
#include <iostream>

CompilationEngine::CompilationEngine(JackTokenizer& tokenizer, const std::string& outputFile)
    : tokenizer_(tokenizer), output_(outputFile) {
    if (!output_.is_open()) {
        std::cerr << "ERROR: Could not open output file " << outputFile << std::endl;
        return;
    }
    // Advance to prime the first token
    if (tokenizer_.hasMoreTokens()) {
        tokenizer_.advance();
    }
}

CompilationEngine::~CompilationEngine() {
    if (output_.is_open()) {
        output_.close();
    }
}

std::string CompilationEngine::indent() const {
    return std::string(indent_level_ * 2, ' ');
}

std::string CompilationEngine::escapeXml(char c) const {
    switch (c) {
        case '<':  return "&lt;";
        case '>':  return "&gt;";
        case '&':  return "&amp;";
        case '"':  return "&quot;";
        default:   return std::string(1, c);
    }
}

void CompilationEngine::writeOpenTag(const std::string& tag) {
    output_ << indent() << "<" << tag << ">\n";
    indent_level_++;
}

void CompilationEngine::writeCloseTag(const std::string& tag) {
    indent_level_--;
    output_ << indent() << "</" << tag << ">\n";
}

void CompilationEngine::writeCurrentToken() {
    TokenType type = tokenizer_.tokenType();
    std::string tag;

    switch (type) {
        case TokenType::KEYWORD:      tag = "keyword"; break;
        case TokenType::SYMBOL:       tag = "symbol"; break;
        case TokenType::IDENTIFIER:   tag = "identifier"; break;
        case TokenType::INT_CONST:    tag = "integerConstant"; break;
        case TokenType::STRING_CONST: tag = "stringConstant"; break;
        default:                      tag = "unknown"; break;
    }

    output_ << indent() << "<" << tag << "> ";
    if (type == TokenType::SYMBOL) {
        output_ << escapeXml(tokenizer_.symbol());
    } else if (type == TokenType::INT_CONST) {
        output_ << tokenizer_.intVal();
    } else if (type == TokenType::STRING_CONST) {
        output_ << tokenizer_.stringVal();
    } else if (type == TokenType::KEYWORD) {
        // Map KeyWord enum back to raw string for XML emission
        static const char* kwStrings[] = {
            "class", "method", "function", "constructor", "int", "boolean", "char",
            "void", "var", "static", "field", "let", "do", "if", "else", "while",
            "return", "true", "false", "null", "this"
        };
        output_ << kwStrings[static_cast<int>(tokenizer_.keyWord())];
    } else {
        output_ << tokenizer_.identifier();
    }
    output_ << " </" << tag << ">\n";
}

void CompilationEngine::process(const std::string& expected) {
    writeCurrentToken();
    if (tokenizer_.hasMoreTokens()) {
        tokenizer_.advance();
    }
}

// 1. 'class' className '{' classVarDec* subroutineDec* '}'
void CompilationEngine::compileClass() {
    writeOpenTag("class");

    process("class");      // 'class'
    process("");           // className
    process("{");          // '{'

    while (tokenizer_.tokenType() == TokenType::KEYWORD &&
          (tokenizer_.keyWord() == KeyWord::STATIC || tokenizer_.keyWord() == KeyWord::FIELD)) {
        compileClassVarDec();
    }

    while (tokenizer_.tokenType() == TokenType::KEYWORD &&
          (tokenizer_.keyWord() == KeyWord::CONSTRUCTOR ||
           tokenizer_.keyWord() == KeyWord::FUNCTION ||
           tokenizer_.keyWord() == KeyWord::METHOD)) {
        compileSubroutine();
    }

    process("}");          // '}'

    writeCloseTag("class");
}

// 2. ('static' | 'field') type varName (',' varName)* ';'
void CompilationEngine::compileClassVarDec() {
    writeOpenTag("classVarDec");

    process(""); // 'static' or 'field'
    process(""); // type
    process(""); // varName

    while (tokenizer_.tokenType() == TokenType::SYMBOL && tokenizer_.symbol() == ',') {
        process(",");
        process(""); // varName
    }

    process(";");

    writeCloseTag("classVarDec");
}

// 3. ('constructor' | 'function' | 'method') ('void' | type) subroutineName '(' parameterList ')' subroutineBody
void CompilationEngine::compileSubroutine() {
    writeOpenTag("subroutineDec");

    process(""); // constructor/function/method
    process(""); // void/type
    process(""); // subroutineName

    process("(");
    compileParameterList();
    process(")");

    // Subroutine body
    writeOpenTag("subroutineBody");
    process("{");

    while (tokenizer_.tokenType() == TokenType::KEYWORD && tokenizer_.keyWord() == KeyWord::VAR) {
        compileVarDec();
    }

    compileStatements();
    process("}");
    writeCloseTag("subroutineBody");

    writeCloseTag("subroutineDec");
}

// 4. ((type varName) (',' type varName)*)?
void CompilationEngine::compileParameterList() {
    writeOpenTag("parameterList");

    if (tokenizer_.tokenType() != TokenType::SYMBOL || tokenizer_.symbol() != ')') {
        process(""); // type
        process(""); // varName

        while (tokenizer_.tokenType() == TokenType::SYMBOL && tokenizer_.symbol() == ',') {
            process(",");
            process(""); // type
            process(""); // varName
        }
    }

    writeCloseTag("parameterList");
}

// 5. 'var' type varName (',' varName)* ';'
void CompilationEngine::compileVarDec() {
    writeOpenTag("varDec");

    process("var");
    process(""); // type
    process(""); // varName

    while (tokenizer_.tokenType() == TokenType::SYMBOL && tokenizer_.symbol() == ',') {
        process(",");
        process(""); // varName
    }

    process(";");

    writeCloseTag("varDec");
}

// 6. statement*
void CompilationEngine::compileStatements() {
    writeOpenTag("statements");

    while (tokenizer_.tokenType() == TokenType::KEYWORD) {
        KeyWord kw = tokenizer_.keyWord();
        if (kw == KeyWord::LET)       compileLet();
        else if (kw == KeyWord::IF)   compileIf();
        else if (kw == KeyWord::WHILE) compileWhile();
        else if (kw == KeyWord::DO)    compileDo();
        else if (kw == KeyWord::RETURN) compileReturn();
        else break;
    }

    writeCloseTag("statements");
}

// 7. 'let' varName ('[' expression ']')? '=' expression ';'
void CompilationEngine::compileLet() {
    writeOpenTag("letStatement");

    process("let");
    process(""); // varName

    if (tokenizer_.tokenType() == TokenType::SYMBOL && tokenizer_.symbol() == '[') {
        process("[");
        compileExpression();
        process("]");
    }

    process("=");
    compileExpression();
    process(";");

    writeCloseTag("letStatement");
}

// 8. 'if' '(' expression ')' '{' statements '}' ('else' '{' statements '}')?
void CompilationEngine::compileIf() {
    writeOpenTag("ifStatement");

    process("if");
    process("(");
    compileExpression();
    process(")");

    process("{");
    compileStatements();
    process("}");

    if (tokenizer_.tokenType() == TokenType::KEYWORD && tokenizer_.keyWord() == KeyWord::ELSE) {
        process("else");
        process("{");
        compileStatements();
        process("}");
    }

    writeCloseTag("ifStatement");
}

// 9. 'while' '(' expression ')' '{' statements '}'
void CompilationEngine::compileWhile() {
    writeOpenTag("whileStatement");

    process("while");
    process("(");
    compileExpression();
    process(")");

    process("{");
    compileStatements();
    process("}");

    writeCloseTag("whileStatement");
}

// 10. 'do' subroutineCall ';'
void CompilationEngine::compileDo() {
    writeOpenTag("doStatement");

    process("do");

    // Subroutine call inline handling
    process(""); // subroutineName or (className|varName)
    if (tokenizer_.tokenType() == TokenType::SYMBOL && tokenizer_.symbol() == '.') {
        process(".");
        process(""); // subroutineName
    }

    process("(");
    compileExpressionList();
    process(")");
    process(";");

    writeCloseTag("doStatement");
}

// 11. 'return' expression? ';'
void CompilationEngine::compileReturn() {
    writeOpenTag("returnStatement");

    process("return");

    if (tokenizer_.tokenType() != TokenType::SYMBOL || tokenizer_.symbol() != ';') {
        compileExpression();
    }

    process(";");

    writeCloseTag("returnStatement");
}

// 12. term (op term)*
void CompilationEngine::compileExpression() {
    writeOpenTag("expression");

    compileTerm();

    // Binary ops in Jack: +, -, *, /, &, |, <, >, =
    std::string ops = "+-*/&|<>= "; 
    while (tokenizer_.tokenType() == TokenType::SYMBOL &&
           ops.find(tokenizer_.symbol()) != std::string::npos &&
           tokenizer_.symbol() != ' ') {
        process(""); // op symbol
        compileTerm();
    }

    writeCloseTag("expression");
}

// 13. Handling LL(1) term choices
void CompilationEngine::compileTerm() {
    writeOpenTag("term");

    TokenType type = tokenizer_.tokenType();

    if (type == TokenType::INT_CONST || type == TokenType::STRING_CONST || type == TokenType::KEYWORD) {
        process("");
    }
    else if (type == TokenType::SYMBOL) {
        char s = tokenizer_.symbol();
        if (s == '(') {
            process("(");
            compileExpression();
            process(")");
        } else if (s == '-' || s == '~') { // Unary operators
            process("");
            compileTerm();
        }
    }
    else if (type == TokenType::IDENTIFIER) {
        writeCurrentToken(); // Write identifier
        tokenizer_.advance();

        if (tokenizer_.tokenType() == TokenType::SYMBOL) {
            char s = tokenizer_.symbol();
            if (s == '[') { // Array entry: x[i]
                process("[");
                compileExpression();
                process("]");
            } else if (s == '(' || s == '.') { // Subroutine call: x() or x.y()
                if (s == '.') {
                    process(".");
                    process(""); // subroutineName
                }
                process("(");
                compileExpressionList();
                process(")");
            }
        }
    }

    writeCloseTag("term");
}

// 14. (expression (',' expression)* )?
void CompilationEngine::compileExpressionList() {
    writeOpenTag("expressionList");

    if (tokenizer_.tokenType() != TokenType::SYMBOL || tokenizer_.symbol() != ')') {
        compileExpression();

        while (tokenizer_.tokenType() == TokenType::SYMBOL && tokenizer_.symbol() == ',') {
            process(",");
            compileExpression();
        }
    }

    writeCloseTag("expressionList");
}
