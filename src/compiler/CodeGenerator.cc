#include "compiler/CodeGenerator.h"
#include <sstream>

namespace compiler {

CodeGenerator::CodeGenerator(const std::string &ir) : ir_(ir) {}

std::string CodeGenerator::generate() {
  output_.clear();

  emit("#include <iostream>");
  emit("#include <string>");
  emit("#include <vector>");
  emit("");
  emit("using namespace std;");
  emit("");

  emit("int main() {");

  emitIndent();
  emit("return 0;");
  emit("}");

  std::ostringstream oss;
  for (auto &line : output_) {
    oss << line << "\n";
  }
  return oss.str();
}

void CodeGenerator::emit(const std::string &line) { output_.push_back(line); }

void CodeGenerator::emitIndent() { output_.push_back("    "); }

std::string CodeGenerator::translateType(const Type &type) {
  switch (type.kind) {
  case TypeKind::INT:
    return "int";
  case TypeKind::FLOAT:
    return "float";
  case TypeKind::DOUBLE:
    return "double";
  case TypeKind::STRING:
    return "std::string";
  case TypeKind::BOOL:
    return "bool";
  case TypeKind::VOID:
    return "void";
  case TypeKind::ARRAY:
    return "std::vector<" + translateType(*type.elementType) + ">";
  case TypeKind::STRUCT:
    return type.structName;
  default:
    return "void";
  }
}

std::string CodeGenerator::translateIROp(const std::string &irOp) {
  if (irOp == "add")
    return "+";
  if (irOp == "sub")
    return "-";
  if (irOp == "mul")
    return "*";
  if (irOp == "div")
    return "/";
  if (irOp == "cmp_eq")
    return "==";
  if (irOp == "cmp_ne")
    return "!=";
  if (irOp == "cmp_lt")
    return "<";
  if (irOp == "cmp_gt")
    return ">";
  if (irOp == "and")
    return "&&";
  if (irOp == "or")
    return "||";
  return irOp;
}

void CodeGenerator::generateStruct(const StructDecl &structDecl) {
  emit("struct " + structDecl.name + " {");
  for (auto &member : structDecl.members) {
    emit("    " + translateType(member.second) + " " + member.first + ";");
  }
  emit("};");
}

void CodeGenerator::generateFunction(const FuncDecl &func) {
  emit(translateType(func.returnType) + " " + func.name + "(");
  for (size_t i = 0; i < func.params.size(); ++i) {
    if (i > 0)
      emit(", ");
    emit(translateType(func.params[i].second) + " " + func.params[i].first);
  }
  emit(") {");

  for (auto &stmt : func.body) {
    generateStatement(*stmt);
  }

  emit("}");
}

void CodeGenerator::generateStatement(const Stmt &stmt) {
  if (stmt.is<VarDecl>()) {
    auto &varDecl = stmt.as<VarDecl>();
    std::string cppType = translateType(varDecl.type);
    if (varDecl.init) {
      std::string initVal = generateExpression(*varDecl.init);
      emit(cppType + " " + varDecl.name + " = " + initVal + ";");
    } else {
      emit(cppType + " " + varDecl.name + ";");
    }
  } else if (stmt.is<ReturnStmt>()) {
    auto &returnStmt = stmt.as<ReturnStmt>();
    if (returnStmt.value) {
      emit("return " + generateExpression(*returnStmt.value) + ";");
    } else {
      emit("return;");
    }
  } else if (stmt.is<ExprStmt>()) {
    if (stmt.as<ExprStmt>().expr) {
      std::string exprVal = generateExpression(*stmt.as<ExprStmt>().expr);
      emit(exprVal + ";");
    }
  } else if (stmt.is<IfStmt>()) {
    auto &ifStmt = stmt.as<IfStmt>();
    std::string cond = generateExpression(*ifStmt.condition);
    emit("if (" + cond + ") {");
    for (auto &s : ifStmt.thenBranch) {
      emit("    ");
      generateStatement(*s);
    }
    emit("}");
    if (!ifStmt.elseBranch.empty()) {
      emit("else {");
      for (auto &s : ifStmt.elseBranch) {
        emit("    ");
        generateStatement(*s);
      }
      emit("}");
    }
  } else if (stmt.is<WhileStmt>()) {
    auto &whileStmt = stmt.as<WhileStmt>();
    std::string cond = generateExpression(*whileStmt.condition);
    emit("while (" + cond + ") {");
    for (auto &s : whileStmt.body) {
      emit("    ");
      generateStatement(*s);
    }
    emit("}");
  } else if (stmt.is<ForStmt>()) {
    auto &forStmt = stmt.as<ForStmt>();
    emit("for (");
    if (forStmt.init) {
      generateStatement(*forStmt.init);
    }
    emit("; ");
    if (forStmt.condition) {
      emit(generateExpression(*forStmt.condition));
    }
    emit("; ");
    if (forStmt.update) {
      emit(generateExpression(*forStmt.update));
    }
    emit(") {");
    for (auto &s : forStmt.body) {
      emit("    ");
      generateStatement(*s);
    }
    emit("}");
  }
}

std::string CodeGenerator::generateExpression(const Expr &expr) {
  if (expr.is<LiteralExpr>()) {
    auto &lit = expr.as<LiteralExpr>();
    if (std::holds_alternative<int>(lit.value)) {
      return std::to_string(std::get<int>(lit.value));
    } else if (std::holds_alternative<double>(lit.value)) {
      return std::to_string(std::get<double>(lit.value));
    } else if (std::holds_alternative<std::string>(lit.value)) {
      return "\"" + std::get<std::string>(lit.value) + "\"";
    } else if (std::holds_alternative<bool>(lit.value)) {
      return std::get<bool>(lit.value) ? "true" : "false";
    }
  } else if (expr.is<VarExpr>()) {
    return expr.as<VarExpr>().name;
  } else if (expr.is<BinaryExpr>()) {
    auto &bin = expr.as<BinaryExpr>();
    std::string left = generateExpression(*bin.left);
    std::string right = generateExpression(*bin.right);
    return "(" + left + " " + translateIROp(bin.op) + " " + right + ")";
  } else if (expr.is<UnaryExpr>()) {
    auto &unary = expr.as<UnaryExpr>();
    std::string operand = generateExpression(*unary.operand);
    if (unary.op == "-") {
      return "(-" + operand + ")";
    } else if (unary.op == "not") {
      return "(!" + operand + ")";
    }
  } else if (expr.is<CallExpr>()) {
    auto &call = expr.as<CallExpr>();
    std::string args;
    for (size_t i = 0; i < call.args.size(); ++i) {
      if (i > 0)
        args += ", ";
      args += generateExpression(*call.args[i]);
    }
    return call.callee + "(" + args + ")";
  } else if (expr.is<IndexExpr>()) {
    auto &index = expr.as<IndexExpr>();
    return generateExpression(*index.array) + "[" +
           generateExpression(*index.index) + "]";
  } else if (expr.is<MemberExpr>()) {
    auto &member = expr.as<MemberExpr>();
    return generateExpression(*member.object) + "." + member.member;
  } else if (expr.is<AssignExpr>()) {
    auto &assign = expr.as<AssignExpr>();
    return generateLValue(*assign.target) + " = " +
           generateExpression(*assign.value);
  }
  return "";
}

std::string CodeGenerator::generateLValue(const Expr &expr) {
  if (expr.is<VarExpr>()) {
    return expr.as<VarExpr>().name;
  } else if (expr.is<IndexExpr>()) {
    auto &index = expr.as<IndexExpr>();
    return generateExpression(*index.array) + "[" +
           generateExpression(*index.index) + "]";
  } else if (expr.is<MemberExpr>()) {
    auto &member = expr.as<MemberExpr>();
    return generateExpression(*member.object) + "." + member.member;
  }
  return "";
}

} // namespace compiler
