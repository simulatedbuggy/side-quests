#include "CodeWriter.h"
#include <iostream>
#include <stdexcept>

CodeWriter::CodeWriter(const std::string& outputFileName, bool emitBootstrap) : labelCounter(0), currentFileName(""), currentFunctionName("")
{
	outFile.open(outputFileName);
	if(!outFile.is_open()) {
		throw std::runtime_error("Could not open output file: " + outputFileName);
	}

	if (emitBootstrap) {
		writeInit();
	}
}

void CodeWriter::setFileName(const std::string& fileName) {
	currentFileName = fileName;
}

void CodeWriter::close() {
	if (outFile.is_open()) {
		outFile.close();
	}
}

CodeWriter::~CodeWriter() {
    if (outFile.is_open()) {
        outFile.close();
    }
}

void CodeWriter::pushFromD() {
    outFile << "    @SP\n"
            << "    A=M\n"
            << "    M=D\n"
            << "    @SP\n"
            << "    M=M+1\n";
}

void CodeWriter::popToD() {
    outFile << "    @SP\n"
            << "    AM=M-1\n"
            << "    D=M\n";
}

void CodeWriter::loadSegmentAddress(const std::string& segment, int index) {
    if (segment == "local")         outFile << "    @LCL\n    D=M\n    @" << index << "\n    A=D+A\n";
    else if (segment == "argument") outFile << "    @ARG\n    D=M\n    @" << index << "\n    A=D+A\n";
    else if (segment == "this")     outFile << "    @THIS\n   D=M\n    @" << index << "\n    A=D+A\n";
    else if (segment == "that")     outFile << "    @THAT\n   D=M\n    @" << index << "\n    A=D+A\n";
    else if (segment == "temp")     outFile << "    @" << (5 + index) << "\n";
    else if (segment == "pointer")  outFile << "    @" << (3 + index) << "\n";
    else if (segment == "static")   outFile << "    @" << currentFileName << "." << index << "\n";
    else throw std::invalid_argument("Invalid segment: " + segment);
}

void CodeWriter::writePushPop(CommandType type, const std::string& segment, int index) {
    outFile << "// " << (type == CommandType::C_PUSH ? "push " : "pop ") << segment << " " << index << "\n";

    if (type == CommandType::C_PUSH) {
        if (segment == "constant") {
            outFile << "    @" << index << "\n"
                    << "    D=A\n";
        } else {
            loadSegmentAddress(segment, index);
            outFile << "    D=M\n";
        }
        pushFromD();
    } 
    else if (type == CommandType::C_POP) {
        loadSegmentAddress(segment, index);
        outFile << "    D=A\n"
                << "    @R13\n"
                << "    M=D\n";
        popToD();
        outFile << "    @R13\n"
                << "    A=M\n"
                << "    M=D\n";
    }
}

void CodeWriter::writeArithmetic(const std::string& command) {
    outFile << "// " << command << "\n";

    if (command == "add") {
        popToD();
        outFile << "    @SP\n    A=M-1\n    M=D+M\n";
    } else if (command == "sub") {
        popToD();
        outFile << "    @SP\n    A=M-1\n    M=M-D\n";
    } else if (command == "neg") {
        outFile << "    @SP\n    A=M-1\n    M=-M\n";
    } else if (command == "and") {
        popToD();
        outFile << "    @SP\n    A=M-1\n    M=M&D\n";
    } else if (command == "or") {
        popToD();
        outFile << "    @SP\n    A=M-1\n    M=M|D\n";
    } else if (command == "not") {
        outFile << "    @SP\n    A=M-1\n    M=!M\n";
    } else if (command == "eq" || command == "gt" || command == "lt") {
        std::string labelTrue = "JUMP_TRUE_" + std::to_string(labelCounter);
        std::string labelEnd  = "JUMP_END_" + std::to_string(labelCounter++);

        std::string jumpType = (command == "eq") ? "JEQ" : (command == "gt") ? "JGT" : "JLT";

        popToD();
        outFile << "    @SP\n"
                << "    A=M-1\n"
                << "    D=M-D\n"
                << "    @" << labelTrue << "\n"
                << "    D;" << jumpType << "\n"
                << "    @SP\n"
                << "    A=M-1\n"
                << "    M=0\n" // False
                << "    @" << labelEnd << "\n"
                << "    0;JMP\n"
                << "(" << labelTrue << ")\n"
                << "    @SP\n"
                << "    A=M-1\n"
                << "    M=-1\n" // True (-1 in Hack 2's complement)
                << "(" << labelEnd << ")\n";
    }
}

std::string CodeWriter::formatLabel(const std::string& label) const {
    if (currentFunctionName.empty()) {
        return label;
    }
    return currentFunctionName + "$" + label;
}

void CodeWriter::writeLabel(const std::string& label) {
    outFile << "// label " << label << "\n"
            << "(" << formatLabel(label) << ")\n";
}

void CodeWriter::writeGoto(const std::string& label) {
    outFile << "// goto " << label << "\n"
            << "    @" << formatLabel(label) << "\n"
            << "    0;JMP\n";
}

void CodeWriter::writeIf(const std::string& label) {
    outFile << "// if-goto " << label << "\n";
    popToD();
    outFile << "    @" << formatLabel(label) << "\n"
            << "    D;JNE\n";
}

void CodeWriter::writeInit() {
    outFile << "// Bootstrapping\n"
            << "    @256\n"
            << "    D=A\n"
            << "    @SP\n"
            << "    M=D\n";
    writeCall("Sys.init", 0);
}

void CodeWriter::writeFunction(const std::string& functionName, int numVars) {
    outFile << "// function " << functionName << " " << numVars << "\n";
    currentFunctionName = functionName;

    // Output entry point label
    outFile << "(" << functionName << ")\n";

    // Initialize k local variables to 0
    for (int i = 0; i < numVars; ++i) {
        outFile << "    @0\n"
                << "    D=A\n";
        pushFromD();
    }
}

void CodeWriter::writeCall(const std::string& functionName, int numArgs) {
    outFile << "// call " << functionName << " " << numArgs << "\n";

    std::string returnLabel = "RETURN_LABEL_" + std::to_string(labelCounter++);

    // 1. Push return address
    outFile << "    @" << returnLabel << "\n"
            << "    D=A\n";
    pushFromD();

    // 2. Push LCL, ARG, THIS, THAT
    const char* segments[] = {"LCL", "ARG", "THIS", "THAT"};
    for (const char* seg : segments) {
        outFile << "    @" << seg << "\n"
                << "    D=M\n";
        pushFromD();
    }

    // 3. ARG = SP - 5 - numArgs
    outFile << "    @SP\n"
            << "    D=M\n"
            << "    @5\n"
            << "    D=D-A\n"
            << "    @" << numArgs << "\n"
            << "    D=D-A\n"
            << "    @ARG\n"
            << "    M=D\n";

    // 4. LCL = SP
    outFile << "    @SP\n"
            << "    D=M\n"
            << "    @LCL\n"
            << "    M=D\n";

    // 5. goto functionName
    outFile << "    @" << functionName << "\n"
            << "    0;JMP\n";

    // 6. (returnLabel)
    outFile << "(" << returnLabel << ")\n";
}

void CodeWriter::writeReturn() {
    outFile << "// return\n";

    // R13 = FRAME (LCL)
    outFile << "    @LCL\n"
            << "    D=M\n"
            << "    @R13\n"
            << "    M=D\n";

    // R14 = RET (*(FRAME - 5))
    outFile << "    @5\n"
            << "    A=D-A\n"
            << "    D=M\n"
            << "    @R14\n"
            << "    M=D\n";

    // *ARG = pop() (Put return value for caller)
    popToD();
    outFile << "    @ARG\n"
            << "    A=M\n"
            << "    M=D\n";

    // SP = ARG + 1
    outFile << "    @ARG\n"
            << "    D=M+1\n"
            << "    @SP\n"
            << "    M=D\n";

    // Restore THAT, THIS, ARG, LCL from FRAME (R13)
    const struct { const char* reg; int offset; } restores[] = {
        {"THAT", 1}, {"THIS", 2}, {"ARG", 3}, {"LCL", 4}
    };

    for (const auto& r : restores) {
        outFile << "    @R13\n"
                << "    D=M\n"
                << "    @" << r.offset << "\n"
                << "    A=D-A\n"
                << "    D=M\n"
                << "    @" << r.reg << "\n"
                << "    M=D\n";
    }

    // goto RET (R14)
    outFile << "    @R14\n"
            << "    A=M\n"
            << "    0;JMP\n";
}
