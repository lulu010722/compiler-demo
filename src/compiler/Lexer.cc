#include "compiler/Lexer.h"
#include <cctype>
#include <unordered_map>

namespace compiler {
namespace lexer {

static const std::unordered_map<std::string, TokenType> keywords = {
    {"int", TokenType::INT},          {"float", TokenType::FLOAT_KW},
    {"double", TokenType::DOUBLE_KW}, {"string", TokenType::STRING},
    {"bool", TokenType::BOOL},        {"if", TokenType::IF},
    {"else", TokenType::ELSE},        {"while", TokenType::WHILE},
    {"for", TokenType::FOR},          {"return", TokenType::RETURN},
    {"struct", TokenType::STRUCT},    {"func", TokenType::FUNC},
    {"var", TokenType::VAR},          {"const", TokenType::CONST},
    {"true", TokenType::TRUE},        {"false", TokenType::FALSE},
    {"and", TokenType::AND},          {"or", TokenType::OR},
    {"not", TokenType::NOT}};

Lexer::Lexer(const std::string &source)
    : source_(source), current_(0), start_(0), line_(1), column_(1) {}

std::vector<Token> Lexer::Tokenize() {
  std::vector<Token> tokens;
  while (!IsAtEnd()) {
    start_ = current_;
    SkipWhitespace();
    if (IsAtEnd())
      break;
    SkipComment();
    if (IsAtEnd())
      break;
    start_ = current_;
    Token token = LexToken();
    tokens.push_back(token);
  }
  tokens.push_back(MakeToken(TokenType::EOF_TOKEN));
  return tokens;
}

void Lexer::Advance() {
  if (!IsAtEnd()) {
    if (source_[current_] == '\n') {
      line_++;
      column_ = 1;
    } else {
      column_++;
    }
    current_++;
  }
}

char Lexer::Peek() const {
  if (IsAtEnd())
    return '\0';
  return source_[current_];
}

char Lexer::PeekNext() const {
  if (current_ + 1 >= source_.length())
    return '\0';
  return source_[current_ + 1];
}

bool Lexer::IsAtEnd() const { return current_ >= source_.length(); }

Token Lexer::MakeToken(TokenType type, const std::string &value) {
  std::string text =
      value.empty() ? source_.substr(start_, current_ - start_) : value;
  return Token(type, text, line_, column_ - static_cast<int>(text.length()));
}

void Lexer::SkipWhitespace() {
  while (!IsAtEnd()) {
    char c = Peek();
    if (c == ' ' || c == '\r' || c == '\n' || c == '\t') {
      Advance();
    } else if (c == '/') {
      if (PeekNext() == '/') {
        while (!IsAtEnd() && Peek() != '\n')
          Advance();
      } else {
        break;
      }
    } else {
      break;
    }
  }
}

void Lexer::SkipComment() {
  if (Peek() == '/' && PeekNext() == '/') {
    while (!IsAtEnd() && Peek() != '\n')
      Advance();
  }
}

Token Lexer::LexToken() {
  char c = Peek();

  if (std::isdigit(c))
    return LexNumber();
  if (std::isalpha(c) || c == '_')
    return LexIdentifier();

  switch (c) {
  case '+':
    Advance();
    return MakeToken(TokenType::PLUS);
  case '-':
    Advance();
    return MakeToken(TokenType::MINUS);
  case '*':
    Advance();
    return MakeToken(TokenType::STAR);
  case '/':
    Advance();
    return MakeToken(TokenType::SLASH);
  case '%':
    Advance();
    return MakeToken(TokenType::PERCENT);
  case '(':
    Advance();
    return MakeToken(TokenType::LPAREN);
  case ')':
    Advance();
    return MakeToken(TokenType::RPAREN);
  case '{':
    Advance();
    return MakeToken(TokenType::LBRACE);
  case '}':
    Advance();
    return MakeToken(TokenType::RBRACE);
  case '[':
    Advance();
    return MakeToken(TokenType::LBRACKET);
  case ']':
    Advance();
    return MakeToken(TokenType::RBRACKET);
  case ';':
    Advance();
    return MakeToken(TokenType::SEMICOLON);
  case ',':
    Advance();
    return MakeToken(TokenType::COMMA);
  case '.':
    Advance();
    return MakeToken(TokenType::DOT);
  case ':':
    Advance();
    return MakeToken(TokenType::COLON);
  case '"':
    return LexString();
  }

  Advance();
  return MakeToken(TokenType::ERROR);
}

Token Lexer::LexIdentifier() {
  while (std::isalnum(Peek()) || Peek() == '_')
    Advance();
  std::string text = source_.substr(start_, current_ - start_);
  auto it = keywords.find(text);
  TokenType type = (it != keywords.end()) ? it->second : TokenType::IDENTIFIER;
  return Token(type, text, line_, column_ - static_cast<int>(text.length()));
}

Token Lexer::LexNumber() {
  while (std::isdigit(Peek()))
    Advance();
  if (Peek() == '.' && std::isdigit(PeekNext())) {
    Advance();
    while (std::isdigit(Peek()))
      Advance();
    return MakeToken(TokenType::DOUBLE);
  }
  return MakeToken(TokenType::INTEGER);
}

Token Lexer::LexString() {
  Advance();
  while (!IsAtEnd() && Peek() != '"') {
    if (Peek() == '\\' && PeekNext() == '"')
      Advance();
    Advance();
  }
  if (IsAtEnd())
    return MakeToken(TokenType::ERROR);
  Advance();
  std::string text = source_.substr(start_ + 1, current_ - start_ - 2);
  return MakeToken(TokenType::STRING, text);
}

}  // namespace lexer
}  // namespace compiler
