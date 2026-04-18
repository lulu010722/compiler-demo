#ifndef COMPILER_PARSER_H
#define COMPILER_PARSER_H

#include "AST.h"
#include "Lexer.h"
#include <memory>
#include <vector>

namespace compiler {
namespace parser {

class Parser {
public:
  explicit Parser(const std::vector<lexer::Token> &tokens);

  ast::Program ParseProgram();
  std::unique_ptr<ast::Expr> ParseExpression();
  std::unique_ptr<ast::Stmt> ParseStatement();

private:
  bool Check(lexer::TokenType type) const;
  bool Match(lexer::TokenType type);
  bool Match(const std::vector<lexer::TokenType> &types);
  lexer::Token Advance();
  lexer::Token Peek() const;
  lexer::Token Previous() const;
  bool IsAtEnd() const;

  void Synchronize();

  ast::Type ParseType();

  std::unique_ptr<ast::Expr> ParsePrimary();
  std::unique_ptr<ast::Expr> ParsePostfix();
  std::unique_ptr<ast::Expr> ParseUnary();
  std::unique_ptr<ast::Expr> ParseFactor();
  std::unique_ptr<ast::Expr> ParseTerm();
  std::unique_ptr<ast::Expr> ParseComparison();
  std::unique_ptr<ast::Expr> ParseEquality();
  std::unique_ptr<ast::Expr> ParseLogicalAnd();
  std::unique_ptr<ast::Expr> ParseLogicalOr();
  std::unique_ptr<ast::Expr> ParseAssignment();
  std::unique_ptr<ast::Expr> ParseExpressionInternal();

  std::unique_ptr<ast::Stmt> ParseIfStatement();
  std::unique_ptr<ast::Stmt> ParseWhileStatement();
  std::unique_ptr<ast::Stmt> ParseForStatement();
  std::unique_ptr<ast::Stmt> ParseReturnStatement();
  std::unique_ptr<ast::Stmt> ParseBlock();
  std::unique_ptr<ast::Stmt> ParseExpressionStatement();
  std::unique_ptr<ast::Stmt> ParseVarDeclaration(bool is_const = false);
  ast::FuncDecl ParseFunctionDeclaration();
  ast::StructDecl ParseStructDeclaration();

  std::vector<lexer::Token> tokens_;
  size_t current_;
};

}  // namespace parser
}  // namespace compiler

#endif // COMPILER_PARSER_H
