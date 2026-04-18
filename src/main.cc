#include <iostream>
#include <fstream>
#include <sstream>
#include <string>

#include "compiler/Lexer.h"
#include "compiler/Parser.h"
#include "compiler/SemanticAnalyzer.h"
#include "compiler/IR.h"
#include "compiler/CodeGenerator.h"

std::string readFile(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        std::cerr << "Error: Cannot open file " << path << std::endl;
        return "";
    }
    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

void writeFile(const std::string& path, const std::string& content) {
    std::ofstream file(path);
    if (!file.is_open()) {
        std::cerr << "Error: Cannot write to file " << path << std::endl;
        return;
    }
    file << content;
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <input_file> [output_file]" << std::endl;
        std::cerr << "  Compiles a source file to C++ code." << std::endl;
        std::cerr << "  If no output file is specified, outputs to stdout." << std::endl;
        return 1;
    }

    std::string inputPath = argv[1];
    std::string outputPath = (argc >= 3) ? argv[2] : "";

    std::string source = readFile(inputPath);
    if (source.empty()) {
        return 1;
    }

    std::cout << "=== Step 1: Lexical Analysis ===" << std::endl;
    compiler::Lexer lexer(source);
    auto tokens = lexer.tokenize();
    std::cout << "Tokenized " << tokens.size() << " tokens" << std::endl;

    std::cout << "\n=== Step 2: Parsing ===" << std::endl;
    compiler::Parser parser(tokens);
    auto program = parser.parseProgram();
    std::cout << "Parsed " << program.functions.size() << " functions, "
              << program.structs.size() << " structs" << std::endl;

    std::cout << "\n=== Step 3: Semantic Analysis ===" << std::endl;
    compiler::SemanticAnalyzer semantic;
    if (!semantic.analyze(program)) {
        std::cerr << "Semantic errors:" << std::endl;
        for (const auto& error : semantic.getErrors()) {
            std::cerr << "  - " << error << std::endl;
        }
        return 1;
    }
    std::cout << "Semantic analysis passed!" << std::endl;

    std::cout << "\n=== Step 4: IR Generation ===" << std::endl;
    compiler::IRBuilder irBuilder;
    std::string ir = irBuilder.generate(program);
    std::cout << "Generated IR:" << std::endl;
    std::cout << ir << std::endl;

    std::cout << "\n=== Step 5: Code Generation ===" << std::endl;
    compiler::CodeGenerator codegen(ir);
    std::string cppCode = codegen.generate();
    std::cout << "Generated C++ code:" << std::endl;
    std::cout << cppCode << std::endl;

    if (!outputPath.empty()) {
        writeFile(outputPath, cppCode);
        std::cout << "\nWrote output to " << outputPath << std::endl;
    }

    return 0;
}
