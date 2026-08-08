#ifndef CODE_WRITER_H
#define CODE_WRITER_H

#include <fstream>
#include <string>
#include "Parser.h" // Includes CommandType definition from Parser.h

class CodeWriter {
public:
    explicit CodeWriter(const std::string& outputFileName, bool emitBootstrap = true);
    ~CodeWriter();

    void setFileName(const std::string& fileName);
    void writeInit();
    void writeArithmetic(const std::string& command);
    void writePushPop(CommandType type, const std::string& segment, int index);
    void writeLabel(const std::string& label);
    void writeGoto(const std::string& label);
    void writeIf(const std::string& label);
    void writeFunction(const std::string& functionName, int numVars);
    void writeCall(const std::string& functionName, int numArgs);
    void writeReturn();
    void close();

private:
    std::ofstream outFile;
    std::string currentFileName;
    std::string currentFunctionName;
    int labelCounter;

    void loadSegmentAddress(const std::string& segment, int index);
    void pushFromD();
    void popToD();
    std::string formatLabel(const std::string& label) const;
};

#endif // CODE_WRITER_H
