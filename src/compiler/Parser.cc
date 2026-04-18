#include "compiler/Parser.h"
#include <algorithm>
#include <stdexcept>

namespace compiler {

Parser::Parser(const std::vector<Token> &tokens)
    : tokens_(tokens), current_(0) {}

Program Parser::parseProgram() {
  Program program;

  while (!isAtEnd()) {
    if (match(TokenType::FUNC)) {
      program.functions.push_back(parseFunctionDeclaration());
    } else if (match(TokenType::STRUCT)) {
      program.structs.push_back(parseStructDeclaration());
    } else {
      auto stmt = parseStatement();
      if (stmt)
        program.statements.push_back(std::move(stmt));
    }
  }

  return program;
}

bool Parser::check(TokenType type) const {
  if (isAtEnd())
    return false;
  return peek().type == type;
}

bool Parser::match(TokenType type) {
  if (check(type)) {
    advance();
    return true;
  }
  return false;
}

bool Parser::match(const std::vector<TokenType> &types) {
  for (auto type : types) {
    if (check(type)) {
      advance();
      return true;
    }
  }
  return false;
}

Token Parser::advance() {
  if (!isAtEnd())
    current_++;
  return previous();
}

Token Parser::peek() const { return tokens_[current_]; }

Token Parser::previous() const { return tokens_[current_ - 1]; }

bool Parser::isAtEnd() const { return peek().type == TokenType::EOF_TOKEN; }

void Parser::synchronize() {
  advance();
  while (!isAtEnd()) {
    if (previous().type == TokenType::SEMICOLON)
      return;
    switch (peek().type) {
    case TokenType::FUNC:
    case TokenType::STRUCT:
    case TokenType::VAR:
    case TokenType::CONST:
    case TokenType::IF:
    case TokenType::WHILE:
    case TokenType::FOR:
    case TokenType::RETURN:
      return;
    default:
      break;
    }
    advance();
  }
}

Type Parser::parseType() {
  if (match(TokenType::INT))
    return Type::Int();
  if (match(TokenType::FLOAT_KW))
    return Type::Float();
  if (match(TokenType::DOUBLE_KW))
    return Type::Double();
  if (match(TokenType::STRING))
    return Type::String();
  if (match(TokenType::BOOL))
    return Type::Bool();
  if (match(TokenType::IDENTIFIER)) {
    std::string name = previous().value;
    if (match(TokenType::LBRACKET)) {
      int size = 0;
      if (check(TokenType::INTEGER)) {
        size = std::stoi(advance().value);
      }
      match(TokenType::RBRACKET);
      return Type::Array(Type::Struct(name), size);
    }
    return Type::Struct(name);
  }
  return Type::Error();
}

std::unique_ptr<Expr> Parser::parseExpression() { return parseAssignment(); }

std::unique_ptr<Stmt> Parser::parseStatement() {
  if (match(TokenType::IF))
    return parseIfStatement();
  if (match(TokenType::WHILE))
    return parseWhileStatement();
  if (match(TokenType::FOR))
    return parseForStatement();
  if (match(TokenType::RETURN))
    return parseReturnStatement();
  if (match(TokenType::LBRACE)) {
    auto stmt = parseBlock();
    match(TokenType::RBRACE);
    return stmt;
  }
  if (match(TokenType::VAR))
    return parseVarDeclaration(false);
  if (match(TokenType::CONST))
    return parseVarDeclaration(true);
  return parseExpressionStatement();
}

std::unique_ptr<Stmt> Parser::parseExpressionStatement() {
  auto expr = parseExpression();
  match(TokenType::SEMICOLON);
  Stmt stmt;
  stmt.variant = ExprStmt{std::move(expr)};
  return std::make_unique<Stmt>(std::move(stmt));
}

std::unique_ptr<Stmt> Parser::parseIfStatement() {
  auto condition = parseExpression();
  match(TokenType::LBRACE);
  std::vector<StmtPtr> thenBranch;
  while (!check(TokenType::RBRACE) && !isAtEnd()) {
    thenBranch.push_back(parseStatement());
  }
  match(TokenType::RBRACE);
  std::vector<StmtPtr> elseBranch;
  if (match(TokenType::ELSE)) {
    match(TokenType::LBRACE);
    while (!check(TokenType::RBRACE) && !isAtEnd()) {
      elseBranch.push_back(parseStatement());
    }
    match(TokenType::RBRACE);
  }
  Stmt stmt;
  stmt.variant = IfStmt{std::move(condition), std::move(thenBranch),
                        std::move(elseBranch)};
  return std::make_unique<Stmt>(std::move(stmt));
}

std::unique_ptr<Stmt> Parser::parseWhileStatement() {
  auto condition = parseExpression();
  match(TokenType::LBRACE);
  std::vector<StmtPtr> body;
  while (!check(TokenType::RBRACE) && !isAtEnd()) {
    body.push_back(parseStatement());
  }
  match(TokenType::RBRACE);
  Stmt stmt;
  stmt.variant = WhileStmt{std::move(condition), std::move(body)};
  return std::make_unique<Stmt>(std::move(stmt));
}

std::unique_ptr<Stmt> Parser::parseForStatement() {
  auto init = parseVarDeclaration(false);
  auto condition = parseExpression();
  match(TokenType::SEMICOLON);
  auto update = parseExpression();
  match(TokenType::LBRACE);
  std::vector<StmtPtr> body;
  while (!check(TokenType::RBRACE) && !isAtEnd()) {
    body.push_back(parseStatement());
  }
  match(TokenType::RBRACE);
  Stmt stmt;
  stmt.variant = ForStmt{std::move(init), std::move(condition),
                         std::move(update), std::move(body)};
  return std::make_unique<Stmt>(std::move(stmt));
}

std::unique_ptr<Stmt> Parser::parseReturnStatement() {
  ExprPtr value = nullptr;
  if (!check(TokenType::LBRACE)) {
    value = parseExpression();
  }
  match(TokenType::SEMICOLON);
  Stmt stmt;
  stmt.variant = ReturnStmt{std::move(value)};
  return std::make_unique<Stmt>(std::move(stmt));
}

std::unique_ptr<Stmt> Parser::parseBlock() {
  match(TokenType::LBRACE);
  std::vector<StmtPtr> stmts;
  while (!check(TokenType::RBRACE) && !isAtEnd()) {
    stmts.push_back(parseStatement());
  }
  match(TokenType::RBRACE);
  Stmt stmt;
  stmt.variant = ExprStmt{nullptr};
  return std::make_unique<Stmt>(std::move(stmt));
}

std::unique_ptr<Stmt> Parser::parseVarDeclaration(bool isConst) {
  std::string name;
  if (match(TokenType::IDENTIFIER)) {
    name = previous().value;
  }
  Type type = Type::Int();
  if (match(TokenType::COLON)) {
    type = parseType();
  }
  ExprPtr init = nullptr;
  if (match(TokenType::ASSIGN)) {
    init = parseExpression();
  }
  match(TokenType::SEMICOLON);
  Stmt stmt;
  stmt.variant =
      VarDecl{std::move(name), std::move(type), std::move(init), isConst};
  return std::make_unique<Stmt>(std::move(stmt));
}

FuncDecl Parser::parseFunctionDeclaration() {
  std::string name;
  if (match(TokenType::IDENTIFIER)) {
    name = previous().value;
  }
  match(TokenType::LPAREN);
  std::vector<std::pair<std::string, Type>> params;
  if (!check(TokenType::RPAREN)) {
    do {
      std::string paramName;
      if (match(TokenType::IDENTIFIER)) {
        paramName = previous().value;
      }
      match(TokenType::COLON);
      Type paramType = parseType();
      params.push_back({std::move(paramName), std::move(paramType)});
    } while (match(TokenType::COMMA));
  }
  match(TokenType::RPAREN);
  match(TokenType::COLON);
  Type returnType = parseType();
  match(TokenType::LBRACE);
  std::vector<StmtPtr> body;
  while (!check(TokenType::RBRACE) && !isAtEnd()) {
    body.push_back(parseStatement());
  }
  match(TokenType::RBRACE);
  return FuncDecl{std::move(name), std::move(returnType), std::move(params),
                std::move(body)};
}

StructDecl Parser::parseStructDeclaration() {
  std::string name;
  if (match(TokenType::IDENTIFIER)) {
    name = previous().value;
  }
  match(TokenType::LBRACE);
  std::vector<std::pair<std::string, Type>> members;
  while (!check(TokenType::RBRACE) && !isAtEnd()) {
    std::string memberName;
    if (match(TokenType::IDENTIFIER)) {
      memberName = previous().value;
    }
    match(TokenType::COLON);
    Type memberType = parseType();
    match(TokenType::SEMICOLON);
    members.push_back({std::move(memberName), std::move(memberType)});
  }
  match(TokenType::RBRACE);
  return StructDecl{std::move(name), std::move(members)};
}

std::unique_ptr<Expr> Parser::parseAssignment() {
  auto expr = parseLogicalOr();
  if (match(TokenType::ASSIGN)) {
    auto value = parseAssignment();
    Expr result;
    result.variant =
        AssignExpr{std::move(const_cast<ExprPtr &>(expr)), std::move(value)};
    return std::make_unique<Expr>(std::move(result));
  }
  return expr;
}

std::unique_ptr<Expr> Parser::parseLogicalOr() {
  auto left = parseLogicalAnd();
  while (match(TokenType::OR)) {
    auto right = parseLogicalAnd();
    Expr result;
    result.variant = BinaryExpr{"or", std::move(left), std::move(right)};
    left = std::make_unique<Expr>(std::move(result));
  }
  return left;
}

std::unique_ptr<Expr> Parser::parseLogicalAnd() {
  auto left = parseEquality();
  while (match(TokenType::AND)) {
    auto right = parseEquality();
    Expr result;
    result.variant = BinaryExpr{"and", std::move(left), std::move(right)};
    left = std::make_unique<Expr>(std::move(result));
  }
  return left;
}

std::unique_ptr<Expr> Parser::parseEquality() {
  auto left = parseComparison();
  while (true) {
    if (match(TokenType::EQ)) {
      auto right = parseComparison();
      Expr result;
      result.variant = BinaryExpr{"==", std::move(left), std::move(right)};
      left = std::make_unique<Expr>(std::move(result));
    } else if (match(TokenType::NE)) {
      auto right = parseComparison();
      Expr result;
      result.variant = BinaryExpr{"!=", std::move(left), std::move(right)};
      left = std::make_unique<Expr>(std::move(result));
    } else {
      break;
    }
  }
  return left;
}

std::unique_ptr<Expr> Parser::parseComparison() {
  auto left = parseTerm();
  while (true) {
    if (match(TokenType::LT)) {
      auto right = parseTerm();
      Expr result;
      result.variant = BinaryExpr{"<", std::move(left), std::move(right)};
      left = std::make_unique<Expr>(std::move(result));
    } else if (match(TokenType::GT)) {
      auto right = parseTerm();
      Expr result;
      result.variant = BinaryExpr{">", std::move(left), std::move(right)};
      left = std::make_unique<Expr>(std::move(result));
    } else if (match(TokenType::LE)) {
      auto right = parseTerm();
      Expr result;
      result.variant = BinaryExpr{"<=", std::move(left), std::move(right)};
      left = std::make_unique<Expr>(std::move(result));
    } else if (match(TokenType::GE)) {
      auto right = parseTerm();
      Expr result;
      result.variant = BinaryExpr{">=", std::move(left), std::move(right)};
      left = std::make_unique<Expr>(std::move(result));
    } else {
      break;
    }
  }
  return left;
}

std::unique_ptr<Expr> Parser::parseTerm() {
  auto left = parseFactor();
  while (true) {
    if (match(TokenType::PLUS)) {
      auto right = parseFactor();
      Expr result;
      result.variant = BinaryExpr{"+", std::move(left), std::move(right)};
      left = std::make_unique<Expr>(std::move(result));
    } else if (match(TokenType::MINUS)) {
      auto right = parseFactor();
      Expr result;
      result.variant = BinaryExpr{"-", std::move(left), std::move(right)};
      left = std::make_unique<Expr>(std::move(result));
    } else {
      break;
    }
  }
  return left;
}

std::unique_ptr<Expr> Parser::parseFactor() {
  auto left = parseUnary();
  while (true) {
    if (match(TokenType::STAR)) {
      auto right = parseUnary();
      Expr result;
      result.variant = BinaryExpr{"*", std::move(left), std::move(right)};
      left = std::make_unique<Expr>(std::move(result));
    } else if (match(TokenType::SLASH)) {
      auto right = parseUnary();
      Expr result;
      result.variant = BinaryExpr{"/", std::move(left), std::move(right)};
      left = std::make_unique<Expr>(std::move(result));
    } else if (match(TokenType::PERCENT)) {
      auto right = parseUnary();
      Expr result;
      result.variant = BinaryExpr{"%", std::move(left), std::move(right)};
      left = std::make_unique<Expr>(std::move(result));
    } else {
      break;
    }
  }
  return left;
}

std::unique_ptr<Expr> Parser::parseUnary() {
  if (match(TokenType::MINUS)) {
    auto operand = parseUnary();
    Expr result;
    result.variant = UnaryExpr{"-", std::move(operand)};
    return std::make_unique<Expr>(std::move(result));
  }
  if (match(TokenType::NOT)) {
    auto operand = parseUnary();
    Expr result;
    result.variant = UnaryExpr{"not", std::move(operand)};
    return std::make_unique<Expr>(std::move(result));
  }
  return parsePostfix();
}

std::unique_ptr<Expr> Parser::parsePostfix() {
  auto expr = parsePrimary();
  while (true) {
    if (match(TokenType::LPAREN)) {
      if (expr->is<VarExpr>()) {
        std::vector<ExprPtr> args;
        if (!check(TokenType::RPAREN)) {
          do {
            args.push_back(parseExpression());
          } while (match(TokenType::COMMA));
        }
        match(TokenType::RPAREN);
        Expr result;
        result.variant =
            CallExpr{std::move(expr->as<VarExpr>().name), std::move(args)};
        expr = std::make_unique<Expr>(std::move(result));
      }
    } else if (match(TokenType::LBRACKET)) {
      auto index = parseExpression();
      match(TokenType::RBRACKET);
      Expr result;
      result.variant = IndexExpr{std::move(expr), std::move(index)};
      expr = std::make_unique<Expr>(std::move(result));
    } else if (match(TokenType::DOT)) {
      std::string member;
      if (match(TokenType::IDENTIFIER)) {
        member = previous().value;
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

std::unique_ptr<Expr> Parser::parsePrimary() {
  if (match(TokenType::INTEGER)) {
    Expr result;
    result.variant = LiteralExpr{std::stoi(previous().value)};
    return std::make_unique<Expr>(std::move(result));
  }
  if (match(TokenType::DOUBLE)) {
    Expr result;
    result.variant = LiteralExpr{std::stod(previous().value)};
    return std::make_unique<Expr>(std::move(result));
  }
  if (match(TokenType::STRING)) {
    Expr result;
    result.variant = LiteralExpr{previous().value};
    return std::make_unique<Expr>(std::move(result));
  }
  if (match(TokenType::TRUE)) {
    Expr result;
    result.variant = LiteralExpr{true};
    return std::make_unique<Expr>(std::move(result));
  }
  if (match(TokenType::FALSE)) {
    Expr result;
    result.variant = LiteralExpr{false};
    return std::make_unique<Expr>(std::move(result));
  }
  if (match(TokenType::IDENTIFIER)) {
    Expr result;
    result.variant = VarExpr{previous().value};
    return std::make_unique<Expr>(std::move(result));
  }
  if (match(TokenType::LPAREN)) {
    auto expr = parseExpression();
    match(TokenType::RPAREN);
    return expr;
  }
  return nullptr;
}

} // namespace compiler
