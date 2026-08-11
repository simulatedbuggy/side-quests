#include "CompilationEngine.h"
#include <stdexcept>
#include <iostream>

CompilationEngine::CompilationEngine(const std::string& input_file, const std::string& output_file)
    : tokenizer_(input_file), vm_writer_(output_file) {
    if (tokenizer_.hasMoreTokens()) {
        tokenizer_.advance();
    }
}

// Generates unique labels like WHILE_EXP0, WHILE_END0
std::string CompilationEngine::generateLabel(const std::string& prefix) {
    return prefix + std::to_string(label_index_++);
}

Segment CompilationEngine::kindToSegment(SymbolKind kind) const {
    switch (kind) {
        case SymbolKind::STATIC: return Segment::STATIC;
        case SymbolKind::FIELD:  return Segment::THIS;
        case SymbolKind::ARG:    return Segment::ARG;
        case SymbolKind::VAR:    return Segment::LOCAL;
        default: throw std::runtime_error("Invalid SymbolKind for VM Segment");
    }
}

// Asserts and consumes expected tokens
void CompilationEngine::process(const std::string& expected_symbol) {
    if (tokenizer_.tokenType() == TokenType::SYMBOL && tokenizer_.symbol() == expected_symbol[0]) {
        if (tokenizer_.hasMoreTokens()) tokenizer_.advance();
    } else {
        throw std::runtime_error("Syntax error: expected symbol " + expected_symbol);
    }
}

void CompilationEngine::processKeyword(KeyWord expected_keyword) {
    if (tokenizer_.tokenType() == TokenType::KEYWORD && tokenizer_.keyWord() == expected_keyword) {
        if (tokenizer_.hasMoreTokens()) tokenizer_.advance();
    } else {
        throw std::runtime_error("Syntax error: unexpected keyword");
    }
}

// ---------------------------------------------------------------------
// Compilation Routines
// ---------------------------------------------------------------------

void CompilationEngine::compileClass() {
    // 'class' className '{'
    processKeyword(KeyWord::CLASS);
    current_class_name_ = tokenizer_.identifier();
    tokenizer_.advance();
    process("{");

    // classVarDec*
    while (tokenizer_.tokenType() == TokenType::KEYWORD &&
          (tokenizer_.keyWord() == KeyWord::STATIC || tokenizer_.keyWord() == KeyWord::FIELD)) {
        compileClassVarDec();
    }

    // subroutineDec*
    while (tokenizer_.tokenType() == TokenType::KEYWORD &&
          (tokenizer_.keyWord() == KeyWord::CONSTRUCTOR || 
           tokenizer_.keyWord() == KeyWord::FUNCTION || 
           tokenizer_.keyWord() == KeyWord::METHOD)) {
        compileSubroutine();
    }

    process("}");
}

void CompilationEngine::compileClassVarDec() {
    // static | field
    SymbolKind kind = (tokenizer_.keyWord() == KeyWord::STATIC) ? SymbolKind::STATIC : SymbolKind::FIELD;
    tokenizer_.advance();

    // type
    std::string type;
    if (tokenizer_.tokenType() == TokenType::KEYWORD) {
        type = tokenizer_.identifier(); // e.g., int, char, boolean
    } else {
        type = tokenizer_.identifier(); // Class name
    }
    tokenizer_.advance();

    // varName (',' varName)* ';'
    while (true) {
        std::string name = tokenizer_.identifier();
        symbol_table_.define(name, type, kind);
        tokenizer_.advance();

        if (tokenizer_.tokenType() == TokenType::SYMBOL && tokenizer_.symbol() == ',') {
            process(",");
        } else {
            break;
        }
    }
    process(";");
}

void CompilationEngine::compileSubroutine() {
    symbol_table_.startSubroutine();
    
    KeyWord subroutine_type = tokenizer_.keyWord(); // CONSTRUCTOR, FUNCTION, or METHOD
    tokenizer_.advance();

    // Skip return type
    tokenizer_.advance();

    std::string subroutine_name = current_class_name_ + "." + tokenizer_.identifier();
    tokenizer_.advance();

    // Methods require 'this' as the first implicit argument
    if (subroutine_type == KeyWord::METHOD) {
        symbol_table_.define("this", current_class_name_, SymbolKind::ARG);
    }

    process("(");
    compileParameterList(subroutine_type == KeyWord::METHOD);
    process(")");

    // Subroutine body
    process("{");
    while (tokenizer_.tokenType() == TokenType::KEYWORD && tokenizer_.keyWord() == KeyWord::VAR) {
        compileVarDec();
    }

    // Emit function header with number of local variables
    int n_vars = symbol_table_.varCount(SymbolKind::VAR);
    vm_writer_.writeFunction(subroutine_name, n_vars);

    // Subroutine setup code
    if (subroutine_type == KeyWord::CONSTRUCTOR) {
        // Allocate memory for fields and anchor 'this'
        int n_fields = symbol_table_.varCount(SymbolKind::FIELD);
        vm_writer_.writePush(Segment::CONST, n_fields);
        vm_writer_.writeCall("Memory.alloc", 1);
        vm_writer_.writePop(Segment::POINTER, 0); // THIS = allocated block
    } else if (subroutine_type == KeyWord::METHOD) {
        // Anchor 'this' to ARG 0
        vm_writer_.writePush(Segment::ARG, 0);
        vm_writer_.writePop(Segment::POINTER, 0);
    }

    compileStatements();
    process("}");
}

void CompilationEngine::compileParameterList(bool is_method) {
    if (tokenizer_.tokenType() == TokenType::SYMBOL && tokenizer_.symbol() == ')') {
        return; // Empty parameter list
    }

    while (true) {
        std::string type = tokenizer_.identifier();
        tokenizer_.advance();
        std::string name = tokenizer_.identifier();
        tokenizer_.advance();

        symbol_table_.define(name, type, SymbolKind::ARG);

        if (tokenizer_.tokenType() == TokenType::SYMBOL && tokenizer_.symbol() == ',') {
            process(",");
        } else {
            break;
        }
    }
}

void CompilationEngine::compileVarDec() {
    processKeyword(KeyWord::VAR);

    std::string type = tokenizer_.identifier();
    tokenizer_.advance();

    while (true) {
        std::string name = tokenizer_.identifier();
        symbol_table_.define(name, type, SymbolKind::VAR);
        tokenizer_.advance();

        if (tokenizer_.tokenType() == TokenType::SYMBOL && tokenizer_.symbol() == ',') {
            process(",");
        } else {
            break;
        }
    }
    process(";");
}

void CompilationEngine::compileStatements() {
    while (tokenizer_.tokenType() == TokenType::KEYWORD) {
        switch (tokenizer_.keyWord()) {
            case KeyWord::LET:    compileLet(); break;
            case KeyWord::DO:     compileDo(); break;
            case KeyWord::IF:     compileIf(); break;
            case KeyWord::WHILE:  compileWhile(); break;
            case KeyWord::RETURN: compileReturn(); break;
            default: return; // End of statements
        }
    }
}

void CompilationEngine::compileLet() {
    processKeyword(KeyWord::LET);

    std::string var_name = tokenizer_.identifier();
    tokenizer_.advance();

    bool is_array = false;
    if (tokenizer_.tokenType() == TokenType::SYMBOL && tokenizer_.symbol() == '[') {
        is_array = true;
        process("[");
        compileExpression();
        process("]");

        // 1. Push base array address and add index offset
        vm_writer_.writePush(kindToSegment(symbol_table_.kindOf(var_name)), symbol_table_.indexOf(var_name));
        vm_writer_.writeArithmetic(Command::ADD);

        // 2. SAVE the target address in TEMP 1 immediately!
        // This prevents RHS array evaluations from clobbering the address.
        vm_writer_.writePop(Segment::TEMP, 1);
    }

    process("=");
    compileExpression(); // Evaluate right-hand side expression
    process(";");

    if (is_array) {
        // 3. Save RHS result in TEMP 0
        vm_writer_.writePop(Segment::TEMP, 0);

        // 4. Restore target address from TEMP 1 to POINTER 1 (THAT)
        vm_writer_.writePush(Segment::TEMP, 1);
        vm_writer_.writePop(Segment::POINTER, 1);

        // 5. Push result back and assign to *THAT
        vm_writer_.writePush(Segment::TEMP, 0);
        vm_writer_.writePop(Segment::THAT, 0);
    } else {
        vm_writer_.writePop(kindToSegment(symbol_table_.kindOf(var_name)), symbol_table_.indexOf(var_name));
    }
}

void CompilationEngine::compileDo() {
    processKeyword(KeyWord::DO);
    compileExpression(); // Handles subroutine call
    vm_writer_.writePop(Segment::TEMP, 0); // Discard return value
    process(";");
}

void CompilationEngine::compileWhile() {
    processKeyword(KeyWord::WHILE);

    std::string exp_label = generateLabel("WHILE_EXP");
    std::string end_label = generateLabel("WHILE_END");

    vm_writer_.writeLabel(exp_label);

    process("(");
    compileExpression();
    process(")");

    vm_writer_.writeArithmetic(Command::NOT);
    vm_writer_.writeIf(end_label);

    process("{");
    compileStatements();
    process("}");

    vm_writer_.writeGoto(exp_label);
    vm_writer_.writeLabel(end_label);
}

void CompilationEngine::compileIf() {
    processKeyword(KeyWord::IF);

    std::string true_label = generateLabel("IF_TRUE");
    std::string false_label = generateLabel("IF_FALSE");
    std::string end_label = generateLabel("IF_END");

    process("(");
    compileExpression();
    process(")");

    vm_writer_.writeIf(true_label);
    vm_writer_.writeGoto(false_label);
    
    vm_writer_.writeLabel(true_label);
    process("{");
    compileStatements();
    process("}");

    if (tokenizer_.tokenType() == TokenType::KEYWORD && tokenizer_.keyWord() == KeyWord::ELSE) {
        vm_writer_.writeGoto(end_label);  
        vm_writer_.writeLabel(false_label);
        processKeyword(KeyWord::ELSE);
        process("{");
        compileStatements();
        process("}");
        vm_writer_.writeLabel(end_label);
    } else {
        vm_writer_.writeGoto(end_label);  
        vm_writer_.writeLabel(false_label);
        vm_writer_.writeLabel(end_label);
    }
}

void CompilationEngine::compileReturn() {
    processKeyword(KeyWord::RETURN);

    if (tokenizer_.tokenType() != TokenType::SYMBOL || tokenizer_.symbol() != ';') {
        compileExpression();
    } else {
        vm_writer_.writePush(Segment::CONST, 0); // Void returns 0
    }

    process(";");
    vm_writer_.writeReturn();
}

void CompilationEngine::compileExpression() {
    compileTerm(); // 1. Compile left-hand term completely

    // (op term)*
    while (tokenizer_.tokenType() == TokenType::SYMBOL) {
        char sym = tokenizer_.symbol();
        if (sym == '+' || sym == '-' || sym == '*' || sym == '/' ||
            sym == '&' || sym == '|' || sym == '<' || sym == '>' || sym == '=') {
            
            tokenizer_.advance(); // Move past operator
            compileTerm();        // 2. Compile right-hand term completely

            // 3. Emit operator VM instruction
            switch (sym) {
                case '+': vm_writer_.writeArithmetic(Command::ADD); break;
                case '-': vm_writer_.writeArithmetic(Command::SUB); break;
                case '*': vm_writer_.writeCall("Math.multiply", 2); break;
                case '/': vm_writer_.writeCall("Math.divide", 2); break;
                case '&': vm_writer_.writeArithmetic(Command::AND); break;
                case '|': vm_writer_.writeArithmetic(Command::OR); break;
                case '<': vm_writer_.writeArithmetic(Command::LT); break;
                case '>': vm_writer_.writeArithmetic(Command::GT); break;
                case '=': vm_writer_.writeArithmetic(Command::EQ); break;
            }
        } else {
            break;
        }
    }
}

void CompilationEngine::compileTerm() {
    TokenType type = tokenizer_.tokenType();

    if (type == TokenType::INT_CONST) {
        vm_writer_.writePush(Segment::CONST, tokenizer_.intVal());
        tokenizer_.advance();
    } else if (type == TokenType::STRING_CONST) {
        std::string str = tokenizer_.stringVal();
        vm_writer_.writePush(Segment::CONST, static_cast<int>(str.length()));
        vm_writer_.writeCall("String.new", 1);
        for (char c : str) {
            vm_writer_.writePush(Segment::CONST, static_cast<int>(c));
            vm_writer_.writeCall("String.appendChar", 2);
        }
        tokenizer_.advance();
    } else if (type == TokenType::KEYWORD) {
        KeyWord kw = tokenizer_.keyWord();
        if (kw == KeyWord::TRUE) {
            vm_writer_.writePush(Segment::CONST, 0);
            vm_writer_.writeArithmetic(Command::NOT); // -1 in 2's complement
        } else if (kw == KeyWord::FALSE || kw == KeyWord::NULL_VAL) {
            vm_writer_.writePush(Segment::CONST, 0);
        } else if (kw == KeyWord::THIS) {
            vm_writer_.writePush(Segment::POINTER, 0);
        }
        tokenizer_.advance();
    } else if (type == TokenType::IDENTIFIER) {
        std::string name = tokenizer_.identifier();
        tokenizer_.advance();

        if (tokenizer_.tokenType() == TokenType::SYMBOL && tokenizer_.symbol() == '[') {
            // Array lookup: varName[expr]
            process("[");
            compileExpression();
            process("]");

            // Calculate address = base + index
            vm_writer_.writePush(kindToSegment(symbol_table_.kindOf(name)), symbol_table_.indexOf(name));
            vm_writer_.writeArithmetic(Command::ADD);

            // Set THAT pointer to address and dereference
            vm_writer_.writePop(Segment::POINTER, 1); // POINTER 1 = THAT address
            vm_writer_.writePush(Segment::THAT, 0);
        } else if (tokenizer_.tokenType() == TokenType::SYMBOL && 
                  (tokenizer_.symbol() == '(' || tokenizer_.symbol() == '.')) {
            // Function / Method call
            std::string func_name = name;
            int n_args = 0;

            if (tokenizer_.symbol() == '.') {
                process(".");
                std::string method_name = tokenizer_.identifier();
                tokenizer_.advance();

                SymbolKind kind = symbol_table_.kindOf(name);
                if (kind != SymbolKind::NONE) {
                    // Method call on an object instance (e.g. obj.method())
                    vm_writer_.writePush(kindToSegment(kind), symbol_table_.indexOf(name));
                    func_name = symbol_table_.typeOf(name) + "." + method_name;
                    n_args = 1;
                } else {
                    // Static function call on a class (e.g. Class.function())
                    func_name = name + "." + method_name;
                }
            } else {
                // Internal method call on 'this' instance (e.g. method())
                vm_writer_.writePush(Segment::POINTER, 0);
                func_name = current_class_name_ + "." + name;
                n_args = 1;
            }

            process("(");
            n_args += compileExpressionList();
            process(")");

            vm_writer_.writeCall(func_name, n_args);
        } else {
            // Simple variable evaluation
            vm_writer_.writePush(kindToSegment(symbol_table_.kindOf(name)), symbol_table_.indexOf(name));
        }
    } else if (type == TokenType::SYMBOL && tokenizer_.symbol() == '(') {
        // Parenthesized sub-expression: (expression)
        process("(");
        compileExpression();
        process(")");
    } else if (type == TokenType::SYMBOL && (tokenizer_.symbol() == '-' || tokenizer_.symbol() == '~')) {
        // Unary operator: -term or ~term
        char op = tokenizer_.symbol();
        tokenizer_.advance();
        compileTerm(); // Parse inner term recursively
        
        if (op == '-') {
            vm_writer_.writeArithmetic(Command::NEG);
        } else if (op == '~') {
            vm_writer_.writeArithmetic(Command::NOT);
        }
    }
}

int CompilationEngine::compileExpressionList() {
    int n_args = 0;
    if (tokenizer_.tokenType() == TokenType::SYMBOL && tokenizer_.symbol() == ')') {
        return n_args; // 0 arguments
    }

    compileExpression();
    n_args++;

    while (tokenizer_.tokenType() == TokenType::SYMBOL && tokenizer_.symbol() == ',') {
        process(",");
        compileExpression();
        n_args++;
    }

    return n_args;
}
