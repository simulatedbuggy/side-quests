#include <iostream>
#include <string>
#include <vector>
#include <sys/stat.h>
#include <dirent.h>
#include "CompilationEngine.h"

// Helper function to check if path is a directory
bool isDirectory(const std::string& path) {
    struct stat statbuf;
    if (stat(path.c_str(), &statbuf) != 0) {
        return false;
    }
    return S_ISDIR(statbuf.st_mode);
}

// Helper function to check if path is a regular file
bool isRegularFile(const std::string& path) {
    struct stat statbuf;
    if (stat(path.c_str(), &statbuf) != 0) {
        return false;
    }
    return S_ISREG(statbuf.st_mode);
}

// Helper function to check if filename ends with .jack
bool hasJackExtension(const std::string& path) {
    if (path.length() >= 5) {
        return path.compare(path.length() - 5, 5, ".jack") == 0;
    }
    return false;
}

// Replaces .jack extension with .vm
std::string getVmPath(const std::string& jack_path) {
    if (hasJackExtension(jack_path)) {
        return jack_path.substr(0, jack_path.length() - 5) + ".vm";
    }
    return jack_path + ".vm";
}

void compileFile(const std::string& jack_file) {
    std::string vm_file = getVmPath(jack_file);

    std::cout << "Compiling: " << jack_file << " -> " << vm_file << std::endl;

    // Instantiate engine for a single file pipeline
    CompilationEngine engine(jack_file, vm_file);
    engine.compileClass();
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: JackCompiler <file.jack | directory>" << std::endl;
        return 1;
    }

    std::string input_path = argv[1];

    try {
        if (isRegularFile(input_path) && hasJackExtension(input_path)) {
            compileFile(input_path);
        } else if (isDirectory(input_path)) {
            DIR* dir = opendir(input_path.c_str());
            if (!dir) {
                std::cerr << "Could not open directory: " << input_path << std::endl;
                return 1;
            }

            struct dirent* entry;
            bool found_jack_file = false;

            while ((entry = readdir(dir)) != nullptr) {
                std::string filename = entry->d_name;
                
                if (hasJackExtension(filename)) {
                    found_jack_file = true;
                    // Format directory path cleanly (ensure trailing slash)
                    std::string full_path = input_path;
                    if (!full_path.empty() && full_path.back() != '/') {
                        full_path += "/";
                    }
                    full_path += filename;

                    compileFile(full_path);
                }
            }
            closedir(dir);

            if (!found_jack_file) {
                std::cerr << "No .jack files found in directory: " << input_path << std::endl;
            }
        } else {
            std::cerr << "Invalid input path or file does not exist." << std::endl;
            return 1;
        }
    } catch (const std::exception& e) {
        std::cerr << "Error during compilation: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
