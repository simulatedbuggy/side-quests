#include <iostream>
#include <string>
#include <vector>
#include <sys/stat.h>
#include <dirent.h>
#include "JackTokenizer.h"
#include "CompilationEngine.h"

// Check if a path is a directory using standard C system stats
bool isDirectory(const std::string& path) {
    struct stat st;
    if (stat(path.c_str(), &st) == 0) {
        return (st.st_mode & S_IFDIR) != 0;
    }
    return false;
}

// Extract base path without .jack extension and append .xml
std::string getOutputXmlPath(const std::string& inputPath) {
    size_t dotPos = inputPath.rfind(".jack");
    if (dotPos != std::string::npos) {
        return inputPath.substr(0, dotPos) + ".xml";
    }
    return inputPath + ".xml";
}

void processSingleFile(const std::string& jackFilePath) {
    std::string xmlFilePath = getOutputXmlPath(jackFilePath);
    
    std::cout << "[+] Compiling: " << jackFilePath << " -> " << xmlFilePath << std::endl;

    JackTokenizer tokenizer(jackFilePath);
    CompilationEngine engine(tokenizer, xmlFilePath);
    engine.compileClass();
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <file.jack | directory_path>" << std::endl;
        return 1;
    }

    std::string inputPath = argv[1];
    std::vector<std::string> filesToProcess;

    if (isDirectory(inputPath)) {
        // Ensure trailing slash for path concatenation
        if (!inputPath.empty() && inputPath.back() != '/' && inputPath.back() != '\\') {
            inputPath += "/";
        }

        DIR* dir = opendir(inputPath.c_str());
        if (dir == nullptr) {
            std::cerr << "ERROR: Could not open directory " << inputPath << std::endl;
            return 1;
        }

        struct dirent* entry;
        while ((entry = readdir(dir)) != nullptr) {
            std::string fileName = entry->d_name;
            // Check if file ends with .jack
            if (fileName.length() > 5 && fileName.substr(fileName.length() - 5) == ".jack") {
                filesToProcess.push_back(inputPath + fileName);
            }
        }
        closedir(dir);

        if (filesToProcess.empty()) {
            std::cerr << "ERROR: No .jack files found in directory: " << inputPath << std::endl;
            return 1;
        }
    } else {
        // Assume single file input
        filesToProcess.push_back(inputPath);
    }

    // Run compiler on resolved file list
    for (const auto& file : filesToProcess) {
        processSingleFile(file);
    }

    std::cout << "Done." << std::endl;
    return 0;
}
