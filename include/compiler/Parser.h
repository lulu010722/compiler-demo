#ifndef COMPILER_PARSER_H
#define COMPILER_PARSER_H

#include "AST.h"
#include "Lexer.h"
#include <memory>
#include <vector>

namespace compiler {

class Parser {
public:
  explicit Parser(const std::vector<Token> &tokens);

  Program parseProgram();
  std::unique_ptr<Expr> parseExpression();
  std::unique_ptr<Stmt> parseStatement();

private:
  bool check(TokenType type) const;
  bool match(TokenType type);
  bool match(const std::vector<TokenType> &types);
  Token advance();
  Token peek() const;
  Token previous() const;
  bool isAtEnd() const;

  void synchronize();

  Type parseType();

  std::unique_ptr<Expr> parsePrimary();
  std::unique_ptr<Expr> parsePostfix();
  std::unique_ptr<Expr> parseUnary();
  std::unique_ptr<Expr> parseFactor();
  std::unique_ptr<Expr> parseTerm();
  std::unique_ptr<Expr> parseComparison();
  std::unique_ptr<Expr> parseEquality();
  std::unique_ptr<Expr> parseLogicalAnd();
  std::unique_ptr<Expr> parseLogicalOr();
  std::unique_ptr<Expr> parseAssignment();
  std::unique_ptr<Expr> parseExpressionInternal();

  std::unique_ptr<Stmt> parseIfStatement();
  std::unique_ptr<Stmt> parseWhileStatement();
  std::unique_ptr<Stmt> parseForStatement();
  std::unique_ptr<Stmt> parseReturnStatement();
  std::unique_ptr<Stmt> parseBlock();
  std::unique_ptr<Stmt> parseExpressionStatement();
  std::unique_ptr<Stmt> parseVarDeclaration(bool isConst = false);
  FuncDecl parseFunctionDeclaration();
  StructDecl parseStructDeclaration();

  std::vector<Token> tokens_;
  size_t current_;
};

} // namespace compiler

#endif // COMPILER_PARSER_H
