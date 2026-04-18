#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#include "compiler/CodeGenerator.h"
#include "compiler/IR.h"
#include "compiler/Lexer.h"
#include "compiler/Parser.h"
#include "compiler/SemanticAnalyzer.h"

using namespace compiler;
using namespace compiler::lexer;
using namespace compiler::parser;
using namespace compiler::semantic;
using namespace compiler::ir;
using namespace compiler::codegen;

std::string ReadFile(const std::string &path) {
  std::ifstream file(path);
  if (!file.is_open()) {
    std::cerr << "Error: Cannot open file " << path << std::endl;
    return "";
  }
  std::stringstream buffer;
  buffer << file.rdbuf();
  return buffer.str();
}

void WriteFile(const std::string &path, const std::string &content) {
  std::ofstream file(path);
  if (!file.is_open()) {
    std::cerr << "Error: Cannot write to file " << path << std::endl;
    return;
  }
  file << content;
}

int main(int argc, char *argv[]) {
  if (argc < 2) {
    std::cerr << "Usage: " << argv[0] << " <input_file> [output_file]"
              << std::endl;
    std::cerr << "  Compiles a source file to C++ code." << std::endl;
    std::cerr << "  If no output file is specified, outputs to stdout."
              << std::endl;
    return 1;
  }

  std::string input_path = argv[1];
  std::string output_path = (argc >= 3) ? argv[2] : "";

  std::string source = ReadFile(input_path);
  if (source.empty()) {
    return 1;
  }

  std::cout << "=== Step 1: Lexical Analysis ===" << std::endl;
  Lexer lexer(source);
  std::vector<Token> tokens = lexer.Tokenize();
  std::cout << "Tokenized " << tokens.size() << " tokens" << std::endl;

  std::cout << "\n=== Step 2: Parsing ===" << std::endl;
  parser::Parser parser(tokens);
  ast::Program program = parser.ParseProgram();
  std::cout << "Parsed " << program.functions.size() << " functions, "
            << program.structs.size() << " structs" << std::endl;

  std::cout << "\n=== Step 3: Semantic Analysis ===" << std::endl;
  semantic::SemanticAnalyzer semantic_analyzer;
  if (!semantic_analyzer.Analyze(program)) {
    std::cerr << "Semantic errors:" << std::endl;
    for (const auto &error : semantic_analyzer.GetErrors()) {
      std::cerr << "  - " << error << std::endl;
    }
    return 1;
  }
  std::cout << "Semantic analysis passed!" << std::endl;

  std::cout << "\n=== Step 4: IR Generation ===" << std::endl;
  ir::IRBuilder ir_builder;
  std::string ir = ir_builder.Generate(program);
  std::cout << "Generated IR:" << std::endl;
  std::cout << ir << std::endl;

  std::cout << "\n=== Step 5: Code Generation ===" << std::endl;
  codegen::CodeGenerator code_generator(ir);
  std::string cpp_code = code_generator.Generate();
  std::cout << "Generated C++ code:" << std::endl;
  std::cout << cpp_code << std::endl;

  if (!output_path.empty()) {
    WriteFile(output_path, cpp_code);
    std::cout << "\nWrote output to " << output_path << std::endl;
  }

  return 0;
}
