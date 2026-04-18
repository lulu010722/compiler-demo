#include "compiler/SemanticAnalyzer.h"
#include <algorithm>

namespace compiler {
namespace semantic {

using namespace ast;

bool SemanticAnalyzer::Analyze(ast::Program &program) {
  errors_.clear();
  functions_.clear();
  structs_.clear();
  scopes_.clear();

  for (auto &structDecl : program.structs) {
    StructInfo info;
    info.name = structDecl.name;
    info.members = structDecl.members;
    structs_[structDecl.name] = info;
  }

  for (auto &func : program.functions) {
    FunctionInfo info;
    info.returnType = func.returnType;
    info.params = func.params;
    functions_[func.name] = info;
  }

  EnterScope();
  for (auto &stmt : program.statements) {
    CheckStatement(*stmt, Type::Void());
  }
  ExitScope();

  for (auto &func : program.functions) {
    EnterScope();
    for (auto &param : func.params) {
      DeclareVariable(param.first, param.second);
    }
    CheckFunction(func);
    ExitScope();
  }

  return errors_.empty();
}

std::vector<std::string> SemanticAnalyzer::GetErrors() const { return errors_; }

void SemanticAnalyzer::CheckFunction(FuncDecl &func) {
  for (auto &stmt : func.body) {
    CheckStatement(*stmt, func.returnType);
  }
}

void SemanticAnalyzer::CheckStatement(Stmt &stmt, const Type &expectedReturn) {
  if (stmt.is<IfStmt>()) {
    auto &ifStmt = stmt.as<IfStmt>();
    Type condType = CheckExpression(*ifStmt.condition);
    if (condType != Type::Bool()) {
      errors_.push_back("Condition must be boolean type");
    }
    for (auto &s : ifStmt.thenBranch) {
      CheckStatement(*s, expectedReturn);
    }
    for (auto &s : ifStmt.elseBranch) {
      CheckStatement(*s, expectedReturn);
    }
  } else if (stmt.is<WhileStmt>()) {
    auto &whileStmt = stmt.as<WhileStmt>();
    Type condType = CheckExpression(*whileStmt.condition);
    if (condType != Type::Bool()) {
      errors_.push_back("Condition must be boolean type");
    }
    for (auto &s : whileStmt.body) {
      CheckStatement(*s, expectedReturn);
    }
  } else if (stmt.is<ForStmt>()) {
    auto &forStmt = stmt.as<ForStmt>();
    if (forStmt.init)
      CheckStatement(*forStmt.init, Type::Void());
    if (forStmt.condition) {
      Type condType = CheckExpression(*forStmt.condition);
      if (condType != Type::Bool()) {
        errors_.push_back("Condition must be boolean type");
      }
    }
    if (forStmt.update)
      CheckExpression(*forStmt.update);
    for (auto &s : forStmt.body) {
      CheckStatement(*s, expectedReturn);
    }
  } else if (stmt.is<ReturnStmt>()) {
    auto &returnStmt = stmt.as<ReturnStmt>();
    if (returnStmt.value) {
      Type retType = CheckExpression(*returnStmt.value);
      if (retType != expectedReturn) {
        errors_.push_back("Return type mismatch");
      }
    } else if (expectedReturn != Type::Void()) {
      errors_.push_back("Expected return value");
    }
  } else if (stmt.is<ExprStmt>()) {
    CheckExpression(*stmt.as<ExprStmt>().expr);
  } else if (stmt.is<VarDecl>()) {
    auto &varDecl = stmt.as<VarDecl>();
    if (varDecl.init) {
      Type initType = CheckExpression(*varDecl.init);
      if (varDecl.type != Type::Error() && initType != Type::Error() &&
          varDecl.type != initType) {
        errors_.push_back("Variable type mismatch: " + varDecl.name);
      }
    }
    DeclareVariable(varDecl.name, varDecl.type);
  }
}

Type SemanticAnalyzer::CheckExpression(Expr &expr) {
  if (expr.is<LiteralExpr>()) {
    auto &lit = expr.as<LiteralExpr>();
    if (std::holds_alternative<int>(lit.value)) {
      return expr.type = Type::Int();
    } else if (std::holds_alternative<double>(lit.value)) {
      return expr.type = Type::Double();
    } else if (std::holds_alternative<std::string>(lit.value)) {
      return expr.type = Type::String();
    } else if (std::holds_alternative<bool>(lit.value)) {
      return expr.type = Type::Bool();
    }
  } else if (expr.is<VarExpr>()) {
    return expr.type = LookupVariable(expr.as<VarExpr>().name);
  } else if (expr.is<BinaryExpr>()) {
    auto &bin = expr.as<BinaryExpr>();
    Type left = CheckExpression(*bin.left);
    Type right = CheckExpression(*bin.right);
    if (bin.op == "==" || bin.op == "!=" || bin.op == "<" || bin.op == ">" ||
        bin.op == "<=" || bin.op == ">=" || bin.op == "and" || bin.op == "or") {
      return expr.type = Type::Bool();
    }
    return expr.type = left;
  } else if (expr.is<UnaryExpr>()) {
    auto &unary = expr.as<UnaryExpr>();
    Type operand = CheckExpression(*unary.operand);
    if (unary.op == "not") {
      return expr.type = Type::Bool();
    }
    return expr.type = operand;
  } else if (expr.is<CallExpr>()) {
    auto &call = expr.as<CallExpr>();
    auto it = functions_.find(call.callee);
    if (it == functions_.end()) {
      errors_.push_back("Unknown function: " + call.callee);
      return expr.type = Type::Error();
    }
    for (auto &arg : call.args) {
      CheckExpression(*arg);
    }
    return expr.type = it->second.returnType;
  } else if (expr.is<IndexExpr>()) {
    auto &index = expr.as<IndexExpr>();
    CheckExpression(*index.array);
    CheckExpression(*index.index);
    if (index.array->type.kind == TypeKind::ARRAY) {
      return expr.type = *index.array->type.elementType;
    }
    return expr.type = Type::Error();
  } else if (expr.is<MemberExpr>()) {
    auto &member = expr.as<MemberExpr>();
    Type objType = CheckExpression(*member.object);
    if (objType.kind == TypeKind::STRUCT) {
      return expr.type = LookupStructMember(objType.structName, member.member);
    }
    return expr.type = Type::Error();
  } else if (expr.is<AssignExpr>()) {
    auto &assign = expr.as<AssignExpr>();
    CheckExpression(*assign.value);
    return expr.type = assign.target->type;
  }
  return expr.type = Type::Error();
}

Type SemanticAnalyzer::LookupVariable(const std::string &name) {
  for (auto it = scopes_.rbegin(); it != scopes_.rend(); ++it) {
    auto varIt = it->find(name);
    if (varIt != it->end()) {
      return varIt->second;
    }
  }
  errors_.push_back("Undefined variable: " + name);
  return Type::Error();
}

Type SemanticAnalyzer::LookupStructMember(const std::string &structName,
                                          const std::string &member) {
  auto it = structs_.find(structName);
  if (it != structs_.end()) {
    for (auto &m : it->second.members) {
      if (m.first == member) {
        return m.second;
      }
    }
    errors_.push_back("Unknown member: " + member);
  } else {
    errors_.push_back("Unknown struct: " + structName);
  }
  return Type::Error();
}

void SemanticAnalyzer::DeclareVariable(const std::string &name,
                                       const Type &type) {
  if (!scopes_.empty()) {
    scopes_.back()[name] = type;
  }
}

void SemanticAnalyzer::EnterScope() { scopes_.push_back({}); }

void SemanticAnalyzer::ExitScope() {
  if (!scopes_.empty()) {
    scopes_.pop_back();
  }
}

bool SemanticAnalyzer::IsInGlobalScope() const { return scopes_.size() <= 1; }

}  // namespace semantic
}  // namespace compiler
