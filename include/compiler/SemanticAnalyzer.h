#ifndef COMPILER_SEMANTIC_H
#define COMPILER_SEMANTIC_H

#include "AST.h"
#include <string>
#include <unordered_map>
#include <vector>

namespace compiler {

struct FunctionInfo {
  Type returnType;
  std::vector<std::pair<std::string, Type>> params;
};

struct StructInfo {
  std::string name;
  std::vector<std::pair<std::string, Type>> members;
};

class SemanticAnalyzer {
public:
  bool analyze(Program &program);
  std::vector<std::string> getErrors() const;

private:
  void checkFunction(FuncDecl &func);
  void checkStruct(StructDecl &structDecl);
  Type checkExpression(Expr &expr);
  void checkStatement(Stmt &stmt, const Type &expectedReturn);

  Type lookupVariable(const std::string &name);
  Type lookupStructMember(const std::string &structName,
                          const std::string &member);
  void declareVariable(const std::string &name, const Type &type);
  void enterScope();
  void exitScope();
  bool isInGlobalScope() const;

  std::vector<std::string> errors_;
  std::unordered_map<std::string, FunctionInfo> functions_;
  std::unordered_map<std::string, StructInfo> structs_;
  std::vector<std::unordered_map<std::string, Type>> scopes_;
};

} // namespace compiler

#endif // COMPILER_SEMANTIC_H
