#ifndef COMPILER_IR_H
#define COMPILER_IR_H

#include "AST.h"
#include <string>
#include <unordered_map>
#include <vector>

namespace compiler {
namespace ir {

enum class IROpcode {
  // Memory
  ALLOC,
  LOAD,
  STORE,
  GETPTR,
  GEPELEM,

  // Arithmetic
  ADD,
  SUB,
  MUL,
  DIV,
  MOD,
  NEG,

  // Comparison
  CMP_EQ,
  CMP_NE,
  CMP_LT,
  CMP_GT,
  CMP_LE,
  CMP_GE,

  // Logical
  AND,
  OR,
  NOT,

  // Control flow
  BR,
  BR_COND,
  LABEL,
  JUMP,

  // Function
  CALL,
  RET,
  PARAM,
  RESULT,

  // Cast
  SEXT,
  ZEXT,
  FPTRUNC,
  FPEXT,
  SITOP,
  UITOF,
  FPTOSI,
  FPTOUI,

  // Special
  NOP,
  PHI
};

const char *ToString(IROpcode op);

struct Value {
  std::string name;
  ast::Type type;
  std::string instruction;
};

class IRBuilder {
public:
  std::string Generate(ast::Program &program);

  void GenerateFunction(const ast::FuncDecl &func);
  void GenerateStatement(const ast::Stmt &stmt);
  ast::Type GenerateExpression(const ast::Expr &expr);

  std::vector<std::string> GetErrors() const;

private:
  std::string MakeUnique(const std::string &prefix);
  std::string GetTypeString(const ast::Type &type);
  std::string GetValueName(const ast::Expr &expr);
  void Emit(const std::string &line);

  int temp_counter_ = 0;
  int label_counter_ = 0;

  std::vector<std::string> output_;
  std::vector<std::string> errors_;
  std::unordered_map<const void *, std::string> value_names_;
};

}  // namespace ir
}  // namespace compiler

#endif // COMPILER_IR_H
