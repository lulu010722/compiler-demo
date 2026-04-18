#include <fstream>
#include <sstream>
#include <string>

#include <gflags/gflags.h>
#include <glog/logging.h>

#include "compiler/CodeGenerator.h"
#include "compiler/IR.h"
#include "compiler/Lexer.h"
#include "compiler/Parser.h"
#include "compiler/SemanticAnalyzer.h"

DEFINE_string(input, "", "Input source file to compile");
DEFINE_string(output, "",
              "Output file for generated C++ code (default: stdout)");
DEFINE_bool(verbose, false, "Enable verbose output");

using namespace compiler;
using namespace compiler::lexer;
using namespace compiler::parser;
using namespace compiler::semantic;
using namespace compiler::ir;
using namespace compiler::codegen;

std::string ReadFile(const std::string &path) {
  std::ifstream file(path);
  if (!file.is_open()) {
    LOG(ERROR) << "Cannot open file " << path;
    return "";
  }
  std::stringstream buffer;
  buffer << file.rdbuf();
  return buffer.str();
}

void WriteFile(const std::string &path, const std::string &content) {
  std::ofstream file(path);
  if (!file.is_open()) {
    LOG(ERROR) << "Cannot write to file " << path;
    return;
  }
  file << content;
}

int main(int argc, char *argv[]) {
  google::InitGoogleLogging(argv[0]);
  google::SetStderrLogging(google::GLOG_INFO);

  gflags::SetUsageMessage("Usage: compiler --input=<source_file> "
                          "[--output=<output_file>] [--verbose]");
  gflags::ParseCommandLineFlags(&argc, &argv, true);

  if (FLAGS_input.empty()) {
    LOG(ERROR) << "--input is required";
    LOG(INFO) << "Usage: compiler --input=<source_file> "
                 "[--output=<output_file>] [--verbose]";
    return 1;
  }

  std::string source = ReadFile(FLAGS_input);
  if (source.empty()) {
    return 1;
  }

  LOG(INFO) << "=== Step 1: Lexical Analysis ===";
  Lexer lexer(source);
  std::vector<Token> tokens = lexer.Tokenize();
  LOG(INFO) << "Tokenized " << tokens.size() << " tokens";

  LOG(INFO) << "=== Step 2: Parsing ===";
  parser::Parser parser(tokens);
  ast::Program program = parser.ParseProgram();
  LOG(INFO) << "Parsed " << program.functions.size() << " functions, "
            << program.structs.size() << " structs";

  LOG(INFO) << "=== Step 3: Semantic Analysis ===";
  semantic::SemanticAnalyzer semantic_analyzer;
  if (!semantic_analyzer.Analyze(program)) {
    LOG(ERROR) << "Semantic analysis failed:";
    for (const auto &error : semantic_analyzer.GetErrors()) {
      LOG(ERROR) << "  - " << error;
    }
    return 1;
  }
  LOG(INFO) << "Semantic analysis passed";

  LOG(INFO) << "=== Step 4: IR Generation ===";
  ir::IRBuilder ir_builder;
  std::string ir = ir_builder.Generate(program);
  LOG(INFO) << "Generated IR:\n" << ir;

  LOG(INFO) << "=== Step 5: Code Generation ===";
  codegen::CodeGenerator code_generator(ir);
  std::string cpp_code = code_generator.Generate();

  if (FLAGS_output.empty()) {
    LOG(INFO) << cpp_code;
  } else {
    WriteFile(FLAGS_output, cpp_code);
    LOG(INFO) << "Wrote output to " << FLAGS_output;
  }

  google::ShutdownGoogleLogging();
  return 0;
}