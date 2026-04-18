#ifndef COMPILER_LEXER_H
#define COMPILER_LEXER_H

#include <memory>
#include <string>
#include <vector>

namespace compiler {
namespace lexer {

enum class TokenType {
  // Literals
  INTEGER,
  FLOAT,
  DOUBLE,
  STRING,
  BOOL,
  IDENTIFIER,
  TRUE,
  FALSE,

  // Keywords
  INT,
  FLOAT_KW,
  DOUBLE_KW,
  STRING_KW,
  BOOL_KW,
  IF,
  ELSE,
  WHILE,
  FOR,
  RETURN,
  STRUCT,
  FUNC,
  VAR,
  CONST,
  AND,
  OR,
  NOT,

  // Operators
  PLUS,
  MINUS,
  STAR,
  SLASH,
  PERCENT,
  EQ,
  NE,
  LT,
  GT,
  LE,
  GE,
  ASSIGN,
  PLUS_EQ,
  MINUS_EQ,
  STAR_EQ,
  SLASH_EQ,

  // Delimiters
  LPAREN,
  RPAREN,
  LBRACE,
  RBRACE,
  LBRACKET,
  RBRACKET,
  SEMICOLON,
  COMMA,
  DOT,
  COLON,

  // Special
  EOF_TOKEN,
  ERROR
};

struct Token {
  TokenType type;
  std::string value;
  int line;
  int column;

  Token(TokenType t, const std::string &v, int l, int c)
      : type(t), value(v), line(l), column(c) {}
};

class Lexer {
public:
  explicit Lexer(const std::string &source);
  std::vector<Token> Tokenize();

private:
  void Advance();
  void SkipWhitespace();
  void SkipComment();
  char Peek() const;
  char PeekNext() const;
  bool IsAtEnd() const;
  Token MakeToken(TokenType type, const std::string &value = "");

  Token LexToken();
  Token LexIdentifier();
  Token LexNumber();
  Token LexString();

  std::string source_;
  size_t current_;
  size_t start_;
  int line_;
  int column_;
};

}  // namespace lexer
}  // namespace compiler

#endif // COMPILER_LEXER_H
