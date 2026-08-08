#include "Parser.h"
#include "CodeWriter.h"
#include <iostream>
#include <vector>
#include <string>
#include <sys/stat.h>

#ifdef _WIN32
    #include <windows.h>
#else
    #include <dirent.h>
#endif

// Helper: Checks if a given path is a directory
bool isDirectory(const std::string& path) {
    struct stat info;
    if (stat(path.c_str(), &info) != 0) {
        return false;
    }
    return (info.st_mode & S_IFDIR) != 0;
}

// Helper: Extracts file name without path and without extension
// e.g., "path/to/Main.vm" -> "Main"
std::string getBaseFileName(const std::string& path) {
    size_t lastSlash = path.find_last_of("/\\");
    std::string fileName = (lastSlash == std::string::npos) ? path : path.substr(lastSlash + 1);
    size_t lastDot = fileName.find_last_of('.');
    return (lastDot == std::string::npos) ? fileName : fileName.substr(0, lastDot);
}

// Helper: Cleans trailing slashes from directory paths
std::string trimTrailingSlash(const std::string& path) {
    if (path.length() > 1 && (path.back() == '/' || path.back() == '\\')) {
        return path.substr(0, path.length() - 1);
    }
    return path;
}

// Helper: Collects all .vm files inside a directory
std::vector<std::string> getVMFilesInDir(const std::string& dirPath) {
    std::vector<std::string> vmFiles;
    std::string cleanDir = trimTrailingSlash(dirPath);

#ifdef _WIN32
    std::string searchPath = cleanDir + "\\*.vm";
    WIN32_FIND_DATAA findData;
    HANDLE hFind = FindFirstFileA(searchPath.c_str(), &findData);

    if (hFind != INVALID_HANDLE_VALUE) {
        do {
            if (!(findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
                vmFiles.push_back(cleanDir + "\\" + findData.cFileName);
            }
        } while (FindNextFileA(hFind, &findData));
        FindClose(hFind);
    }
#else
    DIR* dir = opendir(cleanDir.c_str());
    if (dir != nullptr) {
        struct dirent* entry;
        while ((entry = readdir(dir)) != nullptr) {
            std::string name = entry->d_name;
            if (name.length() > 3 && name.substr(name.length() - 3) == ".vm") {
                vmFiles.push_back(cleanDir + "/" + name);
            }
        }
        closedir(dir);
    }
#endif

    return vmFiles;
}

// Helper: Translates a single .vm file
void translateVMFile(const std::string& vmFilePath, CodeWriter& codeWriter) {
    Parser parser(vmFilePath);
    std::string baseName = getBaseFileName(vmFilePath);
    codeWriter.setFileName(baseName);

    while (parser.hasMoreCommands()) {
        parser.advance();
        CommandType type = parser.commandType();

        switch (type) {
            case CommandType::C_ARITHMETIC:
                codeWriter.writeArithmetic(parser.arg1());
                break;
            case CommandType::C_PUSH:
            case CommandType::C_POP:
                codeWriter.writePushPop(type, parser.arg1(), parser.arg2());
                break;
            case CommandType::C_LABEL:
                codeWriter.writeLabel(parser.arg1());
                break;
            case CommandType::C_GOTO:
                codeWriter.writeGoto(parser.arg1());
                break;
            case CommandType::C_IF:
                codeWriter.writeIf(parser.arg1());
                break;
            case CommandType::C_FUNCTION:
                codeWriter.writeFunction(parser.arg1(), parser.arg2());
                break;
            case CommandType::C_CALL:
                codeWriter.writeCall(parser.arg1(), parser.arg2());
                break;
            case CommandType::C_RETURN:
                codeWriter.writeReturn();
                break;
        }
    }
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <path-to-vm-file-or-directory>\n";
        return 1;
    }

    std::string inputPath = argv[1];
    std::vector<std::string> vmFiles;
    std::string outputPath;
    bool isDir = isDirectory(inputPath);

    if (isDir) {
        std::string cleanDir = trimTrailingSlash(inputPath);
        std::string dirName = getBaseFileName(cleanDir);
        
        // Output file: dirPath/dirName.asm
        outputPath = cleanDir + "/" + dirName + ".asm";
        vmFiles = getVMFilesInDir(cleanDir);
    } else {
        if (inputPath.length() < 3 || inputPath.substr(inputPath.length() - 3) != ".vm") {
            std::cerr << "Error: Input file must end with .vm extension\n";
            return 1;
        }
        vmFiles.push_back(inputPath);
        
        // Output file: replace .vm with .asm
        size_t lastDot = inputPath.find_last_of('.');
        outputPath = inputPath.substr(0, lastDot) + ".asm";
    }

    if (vmFiles.empty()) {
        std::cerr << "Error: No .vm files found at " << inputPath << "\n";
        return 1;
    }

    try {
        // Emit bootstrap code (SP=256, call Sys.init) ONLY for directory translations
        bool emitBootstrap = isDir;

        CodeWriter codeWriter(outputPath, emitBootstrap);

        for (const std::string& vmFile : vmFiles) {
            translateVMFile(vmFile, codeWriter);
        }

        codeWriter.close();
        std::cout << "Successfully generated: " << outputPath << "\n";

    } catch (const std::exception& e) {
        std::cerr << "Translation failed: " << e.what() << "\n";
        return 1;
    }

    return 0;
}
