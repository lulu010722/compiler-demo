#include "compiler/IR.h"
#include <sstream>

namespace compiler {
namespace ir {

using namespace ast;

const char *ToString(IROpcode op) {
  switch (op) {
  case IROpcode::ALLOC:
    return "alloc";
  case IROpcode::LOAD:
    return "load";
  case IROpcode::STORE:
    return "store";
  case IROpcode::ADD:
    return "add";
  case IROpcode::SUB:
    return "sub";
  case IROpcode::MUL:
    return "mul";
  case IROpcode::DIV:
    return "div";
  case IROpcode::CMP_EQ:
    return "cmp_eq";
  case IROpcode::CMP_NE:
    return "cmp_ne";
  case IROpcode::CMP_LT:
    return "cmp_lt";
  case IROpcode::CMP_GT:
    return "cmp_gt";
  case IROpcode::AND:
    return "and";
  case IROpcode::OR:
    return "or";
  case IROpcode::NOT:
    return "not";
  case IROpcode::CALL:
    return "call";
  case IROpcode::RET:
    return "ret";
  case IROpcode::BR:
    return "br";
  case IROpcode::BR_COND:
    return "br_cond";
  case IROpcode::LABEL:
    return "label";
  default:
    return "unknown";
  }
}

std::string IRBuilder::MakeUnique(const std::string &prefix) {
  return prefix + "_" + std::to_string(temp_counter_++);
}

std::string IRBuilder::GetTypeString(const Type &type) {
  switch (type.kind) {
  case TypeKind::INT:
    return "i32";
  case TypeKind::FLOAT:
    return "float";
  case TypeKind::DOUBLE:
    return "double";
  case TypeKind::STRING:
    return "string";
  case TypeKind::BOOL:
    return "i1";
  case TypeKind::ARRAY:
    return GetTypeString(*type.elementType) + "[]";
  case TypeKind::STRUCT:
    return "struct." + type.structName;
  case TypeKind::VOID:
    return "void";
  default:
    return "unknown";
  }
}

std::string IRBuilder::GetValueName(const Expr &expr) {
  auto it = value_names_.find(&expr);
  if (it != value_names_.end()) {
    return it->second;
  }
  std::string name = MakeUnique("tmp");
  value_names_[&expr] = name;
  return name;
}

std::string IRBuilder::Generate(Program &program) {
  output_.clear();
  errors_.clear();
  temp_counter_ = 0;
  label_counter_ = 0;
  value_names_.clear();

  for (auto &structDecl : program.structs) {
    Emit("struct " + structDecl.name + " {");
    for (auto &member : structDecl.members) {
      Emit("  " + member.first + ": " + GetTypeString(member.second));
    }
    Emit("}");
    Emit("");
  }

  for (auto &func : program.functions) {
    GenerateFunction(func);
    Emit("");
  }

  for (auto &stmt : program.statements) {
    GenerateStatement(*stmt);
  }

  std::ostringstream oss;
  for (auto &line : output_) {
    oss << line << "\n";
  }
  return oss.str();
}

void IRBuilder::GenerateFunction(const FuncDecl &func) {
  std::string params;
  for (size_t i = 0; i < func.params.size(); ++i) {
    if (i > 0)
      params += ", ";
    params +=
        func.params[i].first + ": " + GetTypeString(func.params[i].second);
  }
  Emit("func " + func.name + "(" + params +
       "): " + GetTypeString(func.returnType) + " {");

  for (auto &param : func.params) {
    Emit("  " + param.first + " = alloc " + GetTypeString(param.second));
  }

  for (auto &stmt : func.body) {
    GenerateStatement(*stmt);
  }

  Emit("}");
}

void IRBuilder::GenerateStatement(const Stmt &stmt) {
  if (stmt.is<VarDecl>()) {
    auto &varDecl = stmt.as<VarDecl>();
    std::string varName = MakeUnique("var");
    Emit(varName + " = alloc " + GetTypeString(varDecl.type));
    if (varDecl.init) {
      std::string valueName = GetValueName(*varDecl.init);
      Emit("store " + valueName + ", " + varName);
    }
  } else if (stmt.is<ReturnStmt>()) {
    auto &returnStmt = stmt.as<ReturnStmt>();
    if (returnStmt.value) {
      std::string valueName = GetValueName(*returnStmt.value);
      Emit("ret " + valueName);
    } else {
      Emit("ret");
    }
  } else if (stmt.is<ExprStmt>()) {
    if (stmt.as<ExprStmt>().expr) {
      GetValueName(*stmt.as<ExprStmt>().expr);
    }
  } else if (stmt.is<IfStmt>()) {
    auto &ifStmt = stmt.as<IfStmt>();
    std::string condName = GetValueName(*ifStmt.condition);
    std::string thenLabel = "L" + std::to_string(label_counter_++);
    std::string elseLabel = "L" + std::to_string(label_counter_++);
    std::string endLabel = "L" + std::to_string(label_counter_++);
    Emit("br_cond " + condName + ", " + thenLabel + ", " + elseLabel);
    Emit(thenLabel + ":");
    for (auto &s : ifStmt.thenBranch) {
      GenerateStatement(*s);
    }
    Emit("br " + endLabel);
    Emit(elseLabel + ":");
    for (auto &s : ifStmt.elseBranch) {
      GenerateStatement(*s);
    }
    Emit("br " + endLabel);
    Emit(endLabel + ":");
  } else if (stmt.is<WhileStmt>()) {
    auto &whileStmt = stmt.as<WhileStmt>();
    std::string startLabel = "L" + std::to_string(label_counter_++);
    std::string bodyLabel = "L" + std::to_string(label_counter_++);
    std::string endLabel = "L" + std::to_string(label_counter_++);
    Emit("br " + startLabel);
    Emit(startLabel + ":");
    std::string condName = GetValueName(*whileStmt.condition);
    Emit("br_cond " + condName + ", " + bodyLabel + ", " + endLabel);
    Emit(bodyLabel + ":");
    for (auto &s : whileStmt.body) {
      GenerateStatement(*s);
    }
    Emit("br " + startLabel);
    Emit(endLabel + ":");
  }
}

Type IRBuilder::GenerateExpression(const Expr &expr) {
  if (expr.is<LiteralExpr>()) {
    auto &lit = expr.as<LiteralExpr>();
    std::string name = MakeUnique("lit");
    std::string value;
    if (std::holds_alternative<int>(lit.value)) {
      value = std::to_string(std::get<int>(lit.value));
    } else if (std::holds_alternative<double>(lit.value)) {
      value = std::to_string(std::get<double>(lit.value));
    } else if (std::holds_alternative<std::string>(lit.value)) {
      value = "\"" + std::get<std::string>(lit.value) + "\"";
    } else if (std::holds_alternative<bool>(lit.value)) {
      value = std::get<bool>(lit.value) ? "true" : "false";
    }
    Emit(name + " = const " + value);
    value_names_[&expr] = name;
    return expr.type;
  } else if (expr.is<VarExpr>()) {
    std::string name = MakeUnique("load");
    Emit(name + " = load " + expr.as<VarExpr>().name);
    value_names_[&expr] = name;
    return expr.type;
  } else if (expr.is<BinaryExpr>()) {
    auto &bin = expr.as<BinaryExpr>();
    std::string leftName = GetValueName(*bin.left);
    std::string rightName = GetValueName(*bin.right);
    std::string resultName = MakeUnique("binop");
    IROpcode op;
    if (bin.op == "+")
      op = IROpcode::ADD;
    else if (bin.op == "-")
      op = IROpcode::SUB;
    else if (bin.op == "*")
      op = IROpcode::MUL;
    else if (bin.op == "/")
      op = IROpcode::DIV;
    else if (bin.op == "==")
      op = IROpcode::CMP_EQ;
    else if (bin.op == "!=")
      op = IROpcode::CMP_NE;
    else if (bin.op == "<")
      op = IROpcode::CMP_LT;
    else if (bin.op == ">")
      op = IROpcode::CMP_GT;
    else if (bin.op == "and")
      op = IROpcode::AND;
    else if (bin.op == "or")
      op = IROpcode::OR;
    else
      op = IROpcode::ADD;
    Emit(resultName + " = " + std::string(ToString(op)) + " " + leftName +
         ", " + rightName);
    value_names_[&expr] = resultName;
    return expr.type;
  } else if (expr.is<UnaryExpr>()) {
    auto &unary = expr.as<UnaryExpr>();
    std::string operandName = GetValueName(*unary.operand);
    std::string resultName = MakeUnique("unop");
    IROpcode op = unary.op == "-" ? IROpcode::SUB : IROpcode::NOT;
    Emit(resultName + " = " + std::string(ToString(op)) + " " + operandName);
    value_names_[&expr] = resultName;
    return expr.type;
  } else if (expr.is<CallExpr>()) {
    auto &call = expr.as<CallExpr>();
    std::string resultName = MakeUnique("call_result");
    std::string args;
    for (size_t i = 0; i < call.args.size(); ++i) {
      if (i > 0)
        args += ", ";
      args += GetValueName(*call.args[i]);
    }
    Emit(resultName + " = call " + call.callee + "(" + args + ")");
    value_names_[&expr] = resultName;
    return expr.type;
  }
  return expr.type;
}

void IRBuilder::Emit(const std::string &line) { output_.push_back(line); }

std::vector<std::string> IRBuilder::GetErrors() const { return errors_; }

}  // namespace ir
}  // namespace compiler
