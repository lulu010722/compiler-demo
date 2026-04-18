#include "compiler/Parser.h"
#include <algorithm>
#include <stdexcept>

namespace compiler {
namespace parser {

using namespace lexer;
using namespace ast;

Parser::Parser(const std::vector<Token> &tokens)
    : tokens_(tokens), current_(0) {}

ast::Program Parser::ParseProgram() {
  Program program;

  while (!IsAtEnd()) {
    if (Match(TokenType::FUNC)) {
      program.functions.push_back(ParseFunctionDeclaration());
    } else if (Match(TokenType::STRUCT)) {
      program.structs.push_back(ParseStructDeclaration());
    } else {
      auto stmt = ParseStatement();
      if (stmt)
        program.statements.push_back(std::move(stmt));
    }
  }

  return program;
}

bool Parser::Check(lexer::TokenType type) const {
  if (IsAtEnd())
    return false;
  return Peek().type == type;
}

bool Parser::Match(lexer::TokenType type) {
  if (Check(type)) {
    Advance();
    return true;
  }
  return false;
}

bool Parser::Match(const std::vector<lexer::TokenType> &types) {
  for (auto type : types) {
    if (Check(type)) {
      Advance();
      return true;
    }
  }
  return false;
}

lexer::Token Parser::Advance() {
  if (!IsAtEnd())
    current_++;
  return Previous();
}

lexer::Token Parser::Peek() const { return tokens_[current_]; }

lexer::Token Parser::Previous() const { return tokens_[current_ - 1]; }

bool Parser::IsAtEnd() const { return Peek().type == TokenType::EOF_TOKEN; }

void Parser::Synchronize() {
  Advance();
  while (!IsAtEnd()) {
    if (Previous().type == TokenType::SEMICOLON)
      return;
    switch (Peek().type) {
    case lexer::TokenType::FUNC:
    case lexer::TokenType::STRUCT:
    case lexer::TokenType::VAR:
    case lexer::TokenType::CONST:
    case lexer::TokenType::IF:
    case lexer::TokenType::WHILE:
    case lexer::TokenType::FOR:
    case lexer::TokenType::RETURN:
      return;
    default:
      break;
    }
    Advance();
  }
}

Type Parser::ParseType() {
  if (Match(TokenType::INT))
    return Type::Int();
  if (Match(TokenType::FLOAT_KW))
    return Type::Float();
  if (Match(TokenType::DOUBLE_KW))
    return Type::Double();
  if (Match(TokenType::STRING))
    return Type::String();
  if (Match(

          TokenType::BOOL))
    return Type::Bool();
  if (Match(TokenType::IDENTIFIER)) {
    std::string name = Previous().value;
    if (Match(TokenType::LBRACKET)) {
      int size = 0;
      if (Check(TokenType::INTEGER)) {
        size = std::stoi(Advance().value);
      }
      Match(TokenType::RBRACKET);
      return Type::Array(Type::Struct(name), size);
    }
    return Type::Struct(name);
  }
  return Type::Error();
}

std::unique_ptr<Expr> Parser::ParseExpression() { return ParseAssignment(); }

std::unique_ptr<Stmt> Parser::ParseStatement() {
  if (Match(TokenType::IF))
    return ParseIfStatement();
  if (Match(TokenType::WHILE))
    return ParseWhileStatement();
  if (Match(TokenType::FOR))
    return ParseForStatement();
  if (Match(TokenType::RETURN))
    return ParseReturnStatement();
  if (Match(TokenType::LBRACE)) {
    auto stmt = ParseBlock();
    Match(TokenType::RBRACE);
    return stmt;
  }
  if (Match(TokenType::VAR))
    return ParseVarDeclaration(false);
  if (Match(TokenType::CONST))
    return ParseVarDeclaration(true);
  return ParseExpressionStatement();
}

std::unique_ptr<Stmt> Parser::ParseExpressionStatement() {
  auto expr = ParseExpression();
  Match(TokenType::SEMICOLON);
  Stmt stmt;
  stmt.variant = ExprStmt{std::move(expr)};
  return std::make_unique<Stmt>(std::move(stmt));
}

std::unique_ptr<Stmt> Parser::ParseIfStatement() {
  auto condition = ParseExpression();
  Match(TokenType::LBRACE);
  std::vector<StmtPtr> thenBranch;
  while (!Check(TokenType::RBRACE) && !IsAtEnd()) {
    thenBranch.push_back(ParseStatement());
  }
  Match(TokenType::RBRACE);
  std::vector<StmtPtr> elseBranch;
  if (Match(TokenType::ELSE)) {
    Match(TokenType::LBRACE);
    while (!Check(TokenType::RBRACE) && !IsAtEnd()) {
      elseBranch.push_back(ParseStatement());
    }
    Match(TokenType::RBRACE);
  }
  Stmt stmt;
  stmt.variant = IfStmt{std::move(condition), std::move(thenBranch),
                        std::move(elseBranch)};
  return std::make_unique<Stmt>(std::move(stmt));
}

std::unique_ptr<Stmt> Parser::ParseWhileStatement() {
  auto condition = ParseExpression();
  Match(TokenType::LBRACE);
  std::vector<StmtPtr> body;
  while (!Check(lexer::TokenType::RBRACE) && !IsAtEnd()) {
    body.push_back(ParseStatement());
  }
  Match(lexer::TokenType::RBRACE);
  Stmt stmt;
  stmt.variant = WhileStmt{std::move(condition), std::move(body)};
  return std::make_unique<Stmt>(std::move(stmt));
}

std::unique_ptr<Stmt> Parser::ParseForStatement() {
  auto init = ParseVarDeclaration(false);
  auto condition = ParseExpression();
  Match(lexer::TokenType::SEMICOLON);
  auto update = ParseExpression();
  Match(lexer::TokenType::LBRACE);
  std::vector<StmtPtr> body;
  while (!Check(lexer::TokenType::RBRACE) && !IsAtEnd()) {
    body.push_back(ParseStatement());
  }
  Match(lexer::TokenType::RBRACE);
  Stmt stmt;
  stmt.variant = ForStmt{std::move(init), std::move(condition),
                         std::move(update), std::move(body)};
  return std::make_unique<Stmt>(std::move(stmt));
}

std::unique_ptr<Stmt> Parser::ParseReturnStatement() {
  ExprPtr value = nullptr;
  if (!Check(lexer::TokenType::LBRACE)) {
    value = ParseExpression();
  }
  Match(lexer::TokenType::SEMICOLON);
  Stmt stmt;
  stmt.variant = ReturnStmt{std::move(value)};
  return std::make_unique<Stmt>(std::move(stmt));
}

std::unique_ptr<Stmt> Parser::ParseBlock() {
  Match(lexer::TokenType::LBRACE);
  std::vector<StmtPtr> stmts;
  while (!Check(lexer::TokenType::RBRACE) && !IsAtEnd()) {
    stmts.push_back(ParseStatement());
  }
  Match(lexer::TokenType::RBRACE);
  Stmt stmt;
  stmt.variant = ExprStmt{nullptr};
  return std::make_unique<Stmt>(std::move(stmt));
}

std::unique_ptr<Stmt> Parser::ParseVarDeclaration(bool isConst) {
  std::string name;
  if (Match(lexer::TokenType::IDENTIFIER)) {
    name = Previous().value;
  }
  Type type = Type::Int();
  if (Match(lexer::TokenType::COLON)) {
    type = ParseType();
  }
  ExprPtr init = nullptr;
  if (Match(lexer::TokenType::ASSIGN)) {
    init = ParseExpression();
  }
  Match(lexer::TokenType::SEMICOLON);
  Stmt stmt;
  stmt.variant =
      VarDecl{std::move(name), std::move(type), std::move(init), isConst};
  return std::make_unique<Stmt>(std::move(stmt));
}

FuncDecl Parser::ParseFunctionDeclaration() {
  std::string name;
  if (Match(lexer::TokenType::IDENTIFIER)) {
    name = Previous().value;
  }
  Match(lexer::TokenType::LPAREN);
  std::vector<std::pair<std::string, Type>> params;
  if (!Check(lexer::TokenType::RPAREN)) {
    do {
      std::string paramName;
      if (Match(lexer::TokenType::IDENTIFIER)) {
        paramName = Previous().value;
      }
      Match(lexer::TokenType::COLON);
      Type paramType = ParseType();
      params.push_back({std::move(paramName), std::move(paramType)});
    } while (Match(lexer::TokenType::COMMA));
  }
  Match(lexer::TokenType::RPAREN);
  Match(lexer::TokenType::COLON);
  Type returnType = ParseType();
  Match(lexer::TokenType::LBRACE);
  std::vector<StmtPtr> body;
  while (!Check(lexer::TokenType::RBRACE) && !IsAtEnd()) {
    body.push_back(ParseStatement());
  }
  Match(lexer::TokenType::RBRACE);
  return FuncDecl{std::move(name), std::move(returnType), std::move(params),
                  std::move(body)};
}

StructDecl Parser::ParseStructDeclaration() {
  std::string name;
  if (Match(lexer::TokenType::IDENTIFIER)) {
    name = Previous().value;
  }
  Match(lexer::TokenType::LBRACE);
  std::vector<std::pair<std::string, Type>> members;
  while (!Check(lexer::TokenType::RBRACE) && !IsAtEnd()) {
    std::string memberName;
    if (Match(lexer::TokenType::IDENTIFIER)) {
      memberName = Previous().value;
    }
    Match(lexer::TokenType::COLON);
    Type memberType = ParseType();
    Match(lexer::TokenType::SEMICOLON);
    members.push_back({std::move(memberName), std::move(memberType)});
  }
  Match(lexer::TokenType::RBRACE);
  return StructDecl{std::move(name), std::move(members)};
}

std::unique_ptr<Expr> Parser::ParseAssignment() {
  auto expr = ParseLogicalOr();
  if (Match(lexer::TokenType::ASSIGN)) {
    auto value = ParseAssignment();
    Expr result;
    result.variant =
        AssignExpr{std::move(const_cast<ExprPtr &>(expr)), std::move(value)};
    return std::make_unique<Expr>(std::move(result));
  }
  return expr;
}

std::unique_ptr<Expr> Parser::ParseLogicalOr() {
  auto left = ParseLogicalAnd();
  while (Match(lexer::TokenType::OR)) {
    auto right = ParseLogicalAnd();
    Expr result;
    result.variant = BinaryExpr{"or", std::move(left), std::move(right)};
    left = std::make_unique<Expr>(std::move(result));
  }
  return left;
}

std::unique_ptr<Expr> Parser::ParseLogicalAnd() {
  auto left = ParseEquality();
  while (Match(lexer::TokenType::AND)) {
    auto right = ParseEquality();
    Expr result;
    result.variant = BinaryExpr{"and", std::move(left), std::move(right)};
    left = std::make_unique<Expr>(std::move(result));
  }
  return left;
}

std::unique_ptr<Expr> Parser::ParseEquality() {
  auto left = ParseComparison();
  while (true) {
    if (Match(lexer::TokenType::EQ)) {
      auto right = ParseComparison();
      Expr result;
      result.variant = BinaryExpr{"==", std::move(left), std::move(right)};
      left = std::make_unique<Expr>(std::move(result));
    } else if (Match(lexer::TokenType::NE)) {
      auto right = ParseComparison();
      Expr result;
      result.variant = BinaryExpr{"!=", std::move(left), std::move(right)};
      left = std::make_unique<Expr>(std::move(result));
    } else {
      break;
    }
  }
  return left;
}

std::unique_ptr<Expr> Parser::ParseComparison() {
  auto left = ParseTerm();
  while (true) {
    if (Match(lexer::TokenType::LT)) {
      auto right = ParseTerm();
      Expr result;
      result.variant = BinaryExpr{"<", std::move(left), std::move(right)};
      left = std::make_unique<Expr>(std::move(result));
    } else if (Match(lexer::TokenType::GT)) {
      auto right = ParseTerm();
      Expr result;
      result.variant = BinaryExpr{">", std::move(left), std::move(right)};
      left = std::make_unique<Expr>(std::move(result));
    } else if (Match(lexer::TokenType::LE)) {
      auto right = ParseTerm();
      Expr result;
      result.variant = BinaryExpr{"<=", std::move(left), std::move(right)};
      left = std::make_unique<Expr>(std::move(result));
    } else if (Match(lexer::TokenType::GE)) {
      auto right = ParseTerm();
      Expr result;
      result.variant = BinaryExpr{">=", std::move(left), std::move(right)};
      left = std::make_unique<Expr>(std::move(result));
    } else {
      break;
    }
  }
  return left;
}

std::unique_ptr<Expr> Parser::ParseTerm() {
  auto left = ParseFactor();
  while (true) {
    if (Match(lexer::TokenType::PLUS)) {
      auto right = ParseFactor();
      Expr result;
      result.variant = BinaryExpr{"+", std::move(left), std::move(right)};
      left = std::make_unique<Expr>(std::move(result));
    } else if (Match(lexer::TokenType::MINUS)) {
      auto right = ParseFactor();
      Expr result;
      result.variant = BinaryExpr{"-", std::move(left), std::move(right)};
      left = std::make_unique<Expr>(std::move(result));
    } else {
      break;
    }
  }
  return left;
}

std::unique_ptr<Expr> Parser::ParseFactor() {
  auto left = ParseUnary();
  while (true) {
    if (Match(lexer::TokenType::STAR)) {
      auto right = ParseUnary();
      Expr result;
      result.variant = BinaryExpr{"*", std::move(left), std::move(right)};
      left = std::make_unique<Expr>(std::move(result));
    } else if (Match(lexer::TokenType::SLASH)) {
      auto right = ParseUnary();
      Expr result;
      result.variant = BinaryExpr{"/", std::move(left), std::move(right)};
      left = std::make_unique<Expr>(std::move(result));
    } else if (Match(lexer::TokenType::PERCENT)) {
      auto right = ParseUnary();
      Expr result;
      result.variant = BinaryExpr{"%", std::move(left), std::move(right)};
      left = std::make_unique<Expr>(std::move(result));
    } else {
      break;
    }
  }
  return left;
}

std::unique_ptr<Expr> Parser::ParseUnary() {
  if (Match(lexer::TokenType::MINUS)) {
    auto operand = ParseUnary();
    Expr result;
    result.variant = UnaryExpr{"-", std::move(operand)};
    return std::make_unique<Expr>(std::move(result));
  }
  if (Match(lexer::TokenType::NOT)) {
    auto operand = ParseUnary();
    Expr result;
    result.variant = UnaryExpr{"not", std::move(operand)};
    return std::make_unique<Expr>(std::move(result));
  }
  return ParsePostfix();
}

std::unique_ptr<Expr> Parser::ParsePostfix() {
  auto expr = ParsePrimary();
  while (true) {
    if (Match(lexer::TokenType::LPAREN)) {
      if (expr->is<VarExpr>()) {
        std::vector<ExprPtr> args;
        if (!Check(lexer::TokenType::RPAREN)) {
          do {
            args.push_back(ParseExpression());
          } while (Match(lexer::TokenType::COMMA));
        }
        Match(lexer::TokenType::RPAREN);
        Expr result;
        result.variant =
            CallExpr{std::move(expr->as<VarExpr>().name), std::move(args)};
        expr = std::make_unique<Expr>(std::move(result));
      }
    } else if (Match(lexer::TokenType::LBRACKET)) {
      auto index = ParseExpression();
      Match(lexer::TokenType::RBRACKET);
      Expr result;
      result.variant = IndexExpr{std::move(expr), std::move(index)};
      expr = std::make_unique<Expr>(std::move(result));
    } else if (Match(lexer::TokenType::DOT)) {
      std::string member;
      if (Match(lexer::TokenType::IDENTIFIER)) {
        member = Previous().value;
      }
      Expr result;
      result.variant = MemberExpr{std::move(expr), std::move(member)};
      expr = std::make_unique<Expr>(std::move(result));
    } else {
      break;
    }
  }
  return expr;
}

std::unique_ptr<Expr> Parser::ParsePrimary() {
  if (Match(lexer::TokenType::INTEGER)) {
    Expr result;
    result.variant = LiteralExpr{std::stoi(Previous().value)};
    return std::make_unique<Expr>(std::move(result));
  }
  if (Match(lexer::TokenType::DOUBLE)) {
    Expr result;
    result.variant = LiteralExpr{std::stod(Previous().value)};
    return std::make_unique<Expr>(std::move(result));
  }
  if (Match(lexer::TokenType::STRING)) {
    Expr result;
    result.variant = LiteralExpr{Previous().value};
    return std::make_unique<Expr>(std::move(result));
  }
  if (Match(lexer::TokenType::TRUE)) {
    Expr result;
    result.variant = LiteralExpr{true};
    return std::make_unique<Expr>(std::move(result));
  }
  if (Match(lexer::TokenType::FALSE)) {
    Expr result;
    result.variant = LiteralExpr{false};
    return std::make_unique<Expr>(std::move(result));
  }
  if (Match(lexer::TokenType::IDENTIFIER)) {
    Expr result;
    result.variant = VarExpr{Previous().value};
    return std::make_unique<Expr>(std::move(result));
  }
  if (Match(lexer::TokenType::LPAREN)) {
    auto expr = ParseExpression();
    Match(lexer::TokenType::RPAREN);
    return expr;
  }
  return nullptr;
}

} // namespace parser
} // namespace compiler
