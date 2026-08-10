#include "JackTokenizer.h"
#include "CompilationEngine.h"
#include <iostream>
#include <filesystem>

namespace fs = std::filesystem;

void analyzeFile(const fs::path& jackPath) {
    fs::path xmlPath = jackPath;
    xmlPath.replace_extension(".xml");

    std::cout << "[DEBUG] Opening Jack file: " << jackPath.string() << std::endl;
    std::cout << "Analyzing: " << jackPath.string() << " -> " << xmlPath.string() << std::endl;

    JackTokenizer tokenizer(jackPath.string());
    CompilationEngine engine(tokenizer, xmlPath.string());

    std::cout << "[DEBUG] Starting compileClass()..." << std::endl;
    engine.compileClass();
    std::cout << "[DEBUG] Finished compileClass() for " << jackPath.string() << std::endl;
}

int main(int argc, char* argv[]) {
    std::cout << "[DEBUG] JackAnalyzer started with argc = " << argc << std::endl;

    if (argc < 2) {
        std::cerr << "Usage: JackAnalyzer <file.jack | directory>" << std::endl;
        return 1;
    }

    std::cout << "[DEBUG] Received argument: " << argv[1] << std::endl;
    fs::path inputPath(argv[1]);

    // Absolute path resolution for debugging relative path issues
    std::cout << "[DEBUG] Absolute path resolved to: " << fs::absolute(inputPath).string() << std::endl;

    if (!fs::exists(inputPath)) {
        std::cerr << "Error: Path does not exist -> " << inputPath.string() << std::endl;
        return 1;
    }

    std::cout << "[DEBUG] Path exists. Checking type..." << std::endl;
    std::cout << "[DEBUG] is_regular_file: " << (fs::is_regular_file(inputPath) ? "YES" : "NO") << std::endl;
    std::cout << "[DEBUG] is_directory: " << (fs::is_directory(inputPath) ? "YES" : "NO") << std::endl;
    std::cout << "[DEBUG] extension: '" << inputPath.extension().string() << "'" << std::endl;

    if (fs::is_regular_file(inputPath) && inputPath.extension() == ".jack") {
        std::cout << "[DEBUG] Path identified as single .jack file." << std::endl;
        analyzeFile(inputPath);
    } else if (fs::is_directory(inputPath)) {
        std::cout << "[DEBUG] Path identified as directory. Iterating contents..." << std::endl;
        int fileCount = 0;
        for (const auto& entry : fs::directory_iterator(inputPath)) {
            std::cout << "[DEBUG] Found entry: " << entry.path().string() 
                      << " | Ext: '" << entry.path().extension().string() << "'" << std::endl;
            if (entry.is_regular_file() && entry.path().extension() == ".jack") {
                fileCount++;
                analyzeFile(entry.path());
            }
        }
        if (fileCount == 0) {
            std::cout << "[DEBUG] Warning: No .jack files found inside directory " << inputPath.string() << std::endl;
        }
    } else {
        std::cerr << "Error: Input must be a .jack file or a directory containing .jack files." << std::endl;
        return 1;
    }

    std::cout << "[DEBUG] Program execution completed successfully." << std::endl;
    return 0;
}
