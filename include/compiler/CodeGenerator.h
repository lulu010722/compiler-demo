#ifndef COMPILER_CODEGEN_H
#define COMPILER_CODEGEN_H

#include "AST.h"
#include <string>
#include <unordered_map>
#include <vector>

namespace compiler {

class CodeGenerator {
public:
  explicit CodeGenerator(const std::string &ir);
  std::string generate();

private:
  void emit(const std::string &line);
  void emitIndent();
  std::string translateType(const Type &type);
  std::string translateOp(const std::string &op);
  void generateStruct(const StructDecl &structDecl);
  void generateFunction(const FuncDecl &func);
  void generateStatement(const Stmt &stmt);
  std::string generateExpression(const Expr &expr);
  std::string generateLValue(const Expr &expr);

  std::string translateIROp(const std::string &irOp);

  std::string ir_;
  std::vector<std::string> output_;
  std::string currentFunction_;
  std::unordered_map<std::string, std::string> structNames_;
  std::unordered_map<std::string, std::string> localVars_;
  int tempVarCounter_ = 0;
  int labelCounter_ = 0;
};

} // namespace compiler

#endif // COMPILER_CODEGEN_H
