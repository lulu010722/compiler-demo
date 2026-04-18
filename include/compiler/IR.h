#ifndef COMPILER_IR_H
#define COMPILER_IR_H

#include "AST.h"
#include <string>
#include <unordered_map>
#include <vector>

namespace compiler {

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

const char *toString(IROpcode op);

struct Value {
  std::string name;
  Type type;
  std::string instruction;
};

class IRBuilder {
public:
  std::string generate(Program &program);

  void generateFunction(const FuncDecl &func);
  void generateStatement(const Stmt &stmt);
  Type generateExpression(const Expr &expr);

  std::vector<std::string> getErrors() const;

private:
  std::string makeUnique(const std::string &prefix);
  std::string getTypeString(const Type &type);
  std::string getValueName(const Expr &expr);
  void emit(const std::string &line);

  int tempCounter_ = 0;
  int labelCounter_ = 0;

  std::vector<std::string> output_;
  std::vector<std::string> errors_;
  std::unordered_map<const void *, std::string> valueNames_;
};

} // namespace compiler

#endif // COMPILER_IR_H
