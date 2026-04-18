#include "compiler/CodeGenerator.h"
#include <sstream>

namespace compiler {
namespace codegen {

using namespace ast;

CodeGenerator::CodeGenerator(const std::string &ir) : ir_(ir) {}

std::string CodeGenerator::Generate() {
  output_.clear();

  Emit("#include <iostream>");
  Emit("#include <string>");
  Emit("#include <vector>");
  Emit("");
  Emit("using namespace std;");
  Emit("");

  Emit("int main() {");

  EmitIndent();
  Emit("return 0;");
  Emit("}");

  std::ostringstream oss;
  for (auto &line : output_) {
    oss << line << "\n";
  }
  return oss.str();
}

void CodeGenerator::Emit(const std::string &line) { output_.push_back(line); }

void CodeGenerator::EmitIndent() { output_.push_back("    "); }

std::string CodeGenerator::TranslateType(const Type &type) {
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
    return "std::vector<" + TranslateType(*type.elementType) + ">";
  case TypeKind::STRUCT:
    return type.structName;
  default:
    return "void";
  }
}

std::string CodeGenerator::TranslateIrOp(const std::string &irOp) {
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

void CodeGenerator::GenerateStruct(const StructDecl &structDecl) {
  Emit("struct " + structDecl.name + " {");
  for (auto &member : structDecl.members) {
    Emit("    " + TranslateType(member.second) + " " + member.first + ";");
  }
  Emit("};");
}

void CodeGenerator::GenerateFunction(const FuncDecl &func) {
  Emit(TranslateType(func.returnType) + " " + func.name + "(");
  for (size_t i = 0; i < func.params.size(); ++i) {
    if (i > 0)
      Emit(", ");
    Emit(TranslateType(func.params[i].second) + " " + func.params[i].first);
  }
  Emit(") {");

  for (auto &stmt : func.body) {
    GenerateStatement(*stmt);
  }

  Emit("}");
}

void CodeGenerator::GenerateStatement(const Stmt &stmt) {
  if (stmt.is<VarDecl>()) {
    auto &varDecl = stmt.as<VarDecl>();
    std::string cppType = TranslateType(varDecl.type);
    if (varDecl.init) {
      std::string initVal = GenerateExpression(*varDecl.init);
      Emit(cppType + " " + varDecl.name + " = " + initVal + ";");
    } else {
      Emit(cppType + " " + varDecl.name + ";");
    }
  } else if (stmt.is<ReturnStmt>()) {
    auto &returnStmt = stmt.as<ReturnStmt>();
    if (returnStmt.value) {
      Emit("return " + GenerateExpression(*returnStmt.value) + ";");
    } else {
      Emit("return;");
    }
  } else if (stmt.is<ExprStmt>()) {
    if (stmt.as<ExprStmt>().expr) {
      std::string exprVal = GenerateExpression(*stmt.as<ExprStmt>().expr);
      Emit(exprVal + ";");
    }
  } else if (stmt.is<IfStmt>()) {
    auto &ifStmt = stmt.as<IfStmt>();
    std::string cond = GenerateExpression(*ifStmt.condition);
    Emit("if (" + cond + ") {");
    for (auto &s : ifStmt.thenBranch) {
      Emit("    ");
      GenerateStatement(*s);
    }
    Emit("}");
    if (!ifStmt.elseBranch.empty()) {
      Emit("else {");
      for (auto &s : ifStmt.elseBranch) {
        Emit("    ");
        GenerateStatement(*s);
      }
      Emit("}");
    }
  } else if (stmt.is<WhileStmt>()) {
    auto &whileStmt = stmt.as<WhileStmt>();
    std::string cond = GenerateExpression(*whileStmt.condition);
    Emit("while (" + cond + ") {");
    for (auto &s : whileStmt.body) {
      Emit("    ");
      GenerateStatement(*s);
    }
    Emit("}");
  } else if (stmt.is<ForStmt>()) {
    auto &forStmt = stmt.as<ForStmt>();
    Emit("for (");
    if (forStmt.init) {
      GenerateStatement(*forStmt.init);
    }
    Emit("; ");
    if (forStmt.condition) {
      Emit(GenerateExpression(*forStmt.condition));
    }
    Emit("; ");
    if (forStmt.update) {
      Emit(GenerateExpression(*forStmt.update));
    }
    Emit(") {");
    for (auto &s : forStmt.body) {
      Emit("    ");
      GenerateStatement(*s);
    }
    Emit("}");
  }
}

std::string CodeGenerator::GenerateExpression(const Expr &expr) {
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
    std::string left = GenerateExpression(*bin.left);
    std::string right = GenerateExpression(*bin.right);
    return "(" + left + " " + TranslateIrOp(bin.op) + " " + right + ")";
  } else if (expr.is<UnaryExpr>()) {
    auto &unary = expr.as<UnaryExpr>();
    std::string operand = GenerateExpression(*unary.operand);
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
      args += GenerateExpression(*call.args[i]);
    }
    return call.callee + "(" + args + ")";
  } else if (expr.is<IndexExpr>()) {
    auto &index = expr.as<IndexExpr>();
    return GenerateExpression(*index.array) + "[" +
           GenerateExpression(*index.index) + "]";
  } else if (expr.is<MemberExpr>()) {
    auto &member = expr.as<MemberExpr>();
    return GenerateExpression(*member.object) + "." + member.member;
  } else if (expr.is<AssignExpr>()) {
    auto &assign = expr.as<AssignExpr>();
    return GenerateLValue(*assign.target) + " = " +
           GenerateExpression(*assign.value);
  }
  return "";
}

std::string CodeGenerator::GenerateLValue(const Expr &expr) {
  if (expr.is<VarExpr>()) {
    return expr.as<VarExpr>().name;
  } else if (expr.is<IndexExpr>()) {
    auto &index = expr.as<IndexExpr>();
    return GenerateExpression(*index.array) + "[" +
           GenerateExpression(*index.index) + "]";
  } else if (expr.is<MemberExpr>()) {
    auto &member = expr.as<MemberExpr>();
    return GenerateExpression(*member.object) + "." + member.member;
  }
  return "";
}

}  // namespace codegen
}  // namespace compiler
