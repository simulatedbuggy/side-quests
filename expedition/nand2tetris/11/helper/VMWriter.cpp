#include "VMWriter.h"
#include <stdexcept>

VMWriter::VMWriter(const std::string& output_filename) {
    out_file_.open(output_filename);
    if (!out_file_.is_open()) {
        throw std::runtime_error("Failed to open output file: " + output_filename);
    }
}

VMWriter::~VMWriter() {
    close();
}

void VMWriter::close() {
    if (out_file_.is_open()) {
        out_file_.close();
    }
}

void VMWriter::writePush(Segment segment, int index) {
    out_file_ << "push " << segmentToString(segment) << " " << index << "\n";
}

void VMWriter::writePop(Segment segment, int index) {
    out_file_ << "pop " << segmentToString(segment) << " " << index << "\n";
}

void VMWriter::writeArithmetic(Command command) {
    out_file_ << commandToString(command) << "\n";
}

void VMWriter::writeLabel(const std::string& label) {
    out_file_ << "label " << label << "\n";
}

void VMWriter::writeGoto(const std::string& label) {
    out_file_ << "goto " << label << "\n";
}

void VMWriter::writeIf(const std::string& label) {
    out_file_ << "if-goto " << label << "\n";
}

void VMWriter::writeCall(const std::string& name, int nArgs) {
    out_file_ << "call " << name << " " << nArgs << "\n";
}

void VMWriter::writeFunction(const std::string& name, int nVars) {
    out_file_ << "function " << name << " " << nVars << "\n";
}

void VMWriter::writeReturn() {
    out_file_ << "return\n";
}

// Private conversion utilities
std::string VMWriter::segmentToString(Segment segment) const {
    switch (segment) {
        case Segment::CONST:   return "constant";
        case Segment::ARG:     return "argument";
        case Segment::LOCAL:   return "local";
        case Segment::STATIC:  return "static";
        case Segment::THIS:    return "this";
        case Segment::THAT:    return "that";
        case Segment::POINTER: return "pointer";
        case Segment::TEMP:    return "temp";
        default: throw std::runtime_error("Unknown VM Segment");
    }
}

std::string VMWriter::commandToString(Command command) const {
    switch (command) {
        case Command::ADD: return "add";
        case Command::SUB: return "sub";
        case Command::NEG: return "neg";
        case Command::EQ:  return "eq";
        case Command::GT:  return "gt";
        case Command::LT:  return "lt";
        case Command::AND: return "and";
        case Command::OR:  return "or";
        case Command::NOT: return "not";
        default: throw std::runtime_error("Unknown VM Command");
    }
}
