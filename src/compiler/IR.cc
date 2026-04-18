#include "compiler/IR.h"
#include <sstream>

namespace compiler {

const char *toString(IROpcode op) {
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

std::string IRBuilder::makeUnique(const std::string &prefix) {
  return prefix + "_" + std::to_string(tempCounter_++);
}

std::string IRBuilder::getTypeString(const Type &type) {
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
    return getTypeString(*type.elementType) + "[]";
  case TypeKind::STRUCT:
    return "struct." + type.structName;
  case TypeKind::VOID:
    return "void";
  default:
    return "unknown";
  }
}

std::string IRBuilder::getValueName(const Expr &expr) {
  auto it = valueNames_.find(&expr);
  if (it != valueNames_.end()) {
    return it->second;
  }
  std::string name = makeUnique("tmp");
  valueNames_[&expr] = name;
  return name;
}

std::string IRBuilder::generate(Program &program) {
  output_.clear();
  errors_.clear();
  tempCounter_ = 0;
  labelCounter_ = 0;
  valueNames_.clear();

  for (auto &structDecl : program.structs) {
    emit("struct " + structDecl.name + " {");
    for (auto &member : structDecl.members) {
      emit("  " + member.first + ": " + getTypeString(member.second));
    }
    emit("}");
    emit("");
  }

  for (auto &func : program.functions) {
    generateFunction(func);
    emit("");
  }

  for (auto &stmt : program.statements) {
    generateStatement(*stmt);
  }

  std::ostringstream oss;
  for (auto &line : output_) {
    oss << line << "\n";
  }
  return oss.str();
}

void IRBuilder::generateFunction(const FuncDecl &func) {
  std::string params;
  for (size_t i = 0; i < func.params.size(); ++i) {
    if (i > 0)
      params += ", ";
    params +=
        func.params[i].first + ": " + getTypeString(func.params[i].second);
  }
  emit("func " + func.name + "(" + params +
       "): " + getTypeString(func.returnType) + " {");

  for (auto &param : func.params) {
    emit("  " + param.first + " = alloc " + getTypeString(param.second));
  }

  for (auto &stmt : func.body) {
    generateStatement(*stmt);
  }

  emit("}");
}

void IRBuilder::generateStatement(const Stmt &stmt) {
  if (stmt.is<VarDecl>()) {
    auto &varDecl = stmt.as<VarDecl>();
    std::string varName = makeUnique("var");
    emit(varName + " = alloc " + getTypeString(varDecl.type));
    if (varDecl.init) {
      std::string valueName = getValueName(*varDecl.init);
      emit("store " + valueName + ", " + varName);
    }
  } else if (stmt.is<ReturnStmt>()) {
    auto &returnStmt = stmt.as<ReturnStmt>();
    if (returnStmt.value) {
      std::string valueName = getValueName(*returnStmt.value);
      emit("ret " + valueName);
    } else {
      emit("ret");
    }
  } else if (stmt.is<ExprStmt>()) {
    if (stmt.as<ExprStmt>().expr) {
      getValueName(*stmt.as<ExprStmt>().expr);
    }
  } else if (stmt.is<IfStmt>()) {
    auto &ifStmt = stmt.as<IfStmt>();
    std::string condName = getValueName(*ifStmt.condition);
    std::string thenLabel = "L" + std::to_string(labelCounter_++);
    std::string elseLabel = "L" + std::to_string(labelCounter_++);
    std::string endLabel = "L" + std::to_string(labelCounter_++);
    emit("br_cond " + condName + ", " + thenLabel + ", " + elseLabel);
    emit(thenLabel + ":");
    for (auto &s : ifStmt.thenBranch) {
      generateStatement(*s);
    }
    emit("br " + endLabel);
    emit(elseLabel + ":");
    for (auto &s : ifStmt.elseBranch) {
      generateStatement(*s);
    }
    emit("br " + endLabel);
    emit(endLabel + ":");
  } else if (stmt.is<WhileStmt>()) {
    auto &whileStmt = stmt.as<WhileStmt>();
    std::string startLabel = "L" + std::to_string(labelCounter_++);
    std::string bodyLabel = "L" + std::to_string(labelCounter_++);
    std::string endLabel = "L" + std::to_string(labelCounter_++);
    emit("br " + startLabel);
    emit(startLabel + ":");
    std::string condName = getValueName(*whileStmt.condition);
    emit("br_cond " + condName + ", " + bodyLabel + ", " + endLabel);
    emit(bodyLabel + ":");
    for (auto &s : whileStmt.body) {
      generateStatement(*s);
    }
    emit("br " + startLabel);
    emit(endLabel + ":");
  }
}

Type IRBuilder::generateExpression(const Expr &expr) {
  if (expr.is<LiteralExpr>()) {
    auto &lit = expr.as<LiteralExpr>();
    std::string name = makeUnique("lit");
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
    emit(name + " = const " + value);
    valueNames_[&expr] = name;
    return expr.type;
  } else if (expr.is<VarExpr>()) {
    std::string name = makeUnique("load");
    emit(name + " = load " + expr.as<VarExpr>().name);
    valueNames_[&expr] = name;
    return expr.type;
  } else if (expr.is<BinaryExpr>()) {
    auto &bin = expr.as<BinaryExpr>();
    std::string leftName = getValueName(*bin.left);
    std::string rightName = getValueName(*bin.right);
    std::string resultName = makeUnique("binop");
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
    emit(resultName + " = " + std::string(toString(op)) + " " + leftName +
         ", " + rightName);
    valueNames_[&expr] = resultName;
    return expr.type;
  } else if (expr.is<UnaryExpr>()) {
    auto &unary = expr.as<UnaryExpr>();
    std::string operandName = getValueName(*unary.operand);
    std::string resultName = makeUnique("unop");
    IROpcode op = unary.op == "-" ? IROpcode::SUB : IROpcode::NOT;
    emit(resultName + " = " + std::string(toString(op)) + " " + operandName);
    valueNames_[&expr] = resultName;
    return expr.type;
  } else if (expr.is<CallExpr>()) {
    auto &call = expr.as<CallExpr>();
    std::string resultName = makeUnique("call_result");
    std::string args;
    for (size_t i = 0; i < call.args.size(); ++i) {
      if (i > 0)
        args += ", ";
      args += getValueName(*call.args[i]);
    }
    emit(resultName + " = call " + call.callee + "(" + args + ")");
    valueNames_[&expr] = resultName;
    return expr.type;
  }
  return expr.type;
}

void IRBuilder::emit(const std::string &line) { output_.push_back(line); }

std::vector<std::string> IRBuilder::getErrors() const { return errors_; }

} // namespace compiler
