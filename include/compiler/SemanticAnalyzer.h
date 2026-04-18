#ifndef COMPILER_SEMANTIC_H
#define COMPILER_SEMANTIC_H

#include "AST.h"
#include <string>
#include <unordered_map>
#include <vector>

namespace compiler {
namespace semantic {

struct FunctionInfo {
  ast::Type returnType;
  std::vector<std::pair<std::string, ast::Type>> params;
};

struct StructInfo {
  std::string name;
  std::vector<std::pair<std::string, ast::Type>> members;
};

class SemanticAnalyzer {
public:
  bool Analyze(ast::Program &program);
  std::vector<std::string> GetErrors() const;

private:
  void CheckFunction(ast::FuncDecl &func);
  void CheckStruct(ast::StructDecl &structDecl);
  ast::Type CheckExpression(ast::Expr &expr);
  void CheckStatement(ast::Stmt &stmt, const ast::Type &expectedReturn);

  ast::Type LookupVariable(const std::string &name);
  ast::Type LookupStructMember(const std::string &structName,
                          const std::string &member);
  void DeclareVariable(const std::string &name, const ast::Type &type);
  void EnterScope();
  void ExitScope();
  bool IsInGlobalScope() const;

  std::vector<std::string> errors_;
  std::unordered_map<std::string, FunctionInfo> functions_;
  std::unordered_map<std::string, StructInfo> structs_;
  std::vector<std::unordered_map<std::string, ast::Type>> scopes_;
};

}  // namespace semantic
}  // namespace compiler

#endif // COMPILER_SEMANTIC_H
