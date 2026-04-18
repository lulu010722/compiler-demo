#ifndef COMPILER_CODEGEN_H
#define COMPILER_CODEGEN_H

#include "AST.h"
#include <string>
#include <unordered_map>
#include <vector>

namespace compiler {
namespace codegen {

class CodeGenerator {
public:
  explicit CodeGenerator(const std::string &ir);
  std::string Generate();

private:
  void Emit(const std::string &line);
  void EmitIndent();
  std::string TranslateType(const ast::Type &type);
  std::string TranslateOp(const std::string &op);
  void GenerateStruct(const ast::StructDecl &structDecl);
  void GenerateFunction(const ast::FuncDecl &func);
  void GenerateStatement(const ast::Stmt &stmt);
  std::string GenerateExpression(const ast::Expr &expr);
  std::string GenerateLValue(const ast::Expr &expr);

  std::string TranslateIrOp(const std::string &irOp);

  std::string ir_;
  std::vector<std::string> output_;
  std::string current_function_;
  std::unordered_map<std::string, std::string> struct_names_;
  std::unordered_map<std::string, std::string> local_vars_;
  int temp_var_counter_ = 0;
  int label_counter_ = 0;
};

}  // namespace codegen
}  // namespace compiler

#endif // COMPILER_CODEGEN_H
