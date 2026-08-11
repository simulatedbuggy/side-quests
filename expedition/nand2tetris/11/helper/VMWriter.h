#pragma once

#include <string>
#include <fstream>

enum class Segment {
    CONST,
    ARG,
    LOCAL,
    STATIC,
    THIS,
    THAT,
    POINTER,
    TEMP
};

enum class Command {
    ADD,
    SUB,
    NEG,
    EQ,
    GT,
    LT,
    AND,
    OR,
    NOT
};

class VMWriter {
public:
    explicit VMWriter(const std::string& output_filename);
    ~VMWriter();

    // VM memory instructions
    void writePush(Segment segment, int index);
    void writePop(Segment segment, int index);

    // VM arithmetic / logical instructions
    void writeArithmetic(Command command);

    // VM branching instructions
    void writeLabel(const std::string& label);
    void writeGoto(const std::string& label);
    void writeIf(const std::string& label);

    // VM function call and return instructions
    void writeCall(const std::string& name, int nArgs);
    void writeFunction(const std::string& name, int nVars);
    void writeReturn();

    // Closes the underlying file stream
    void close();

private:
    std::ofstream out_file_;

    // Helper functions to convert Enums to VM string representation
    std::string segmentToString(Segment segment) const;
    std::string commandToString(Command command) const;
};
