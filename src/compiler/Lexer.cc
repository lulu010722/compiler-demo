#include "compiler/Lexer.h"
#include <cctype>
#include <unordered_map>

namespace compiler {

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

std::vector<Token> Lexer::tokenize() {
  std::vector<Token> tokens;
  while (!isAtEnd()) {
    start_ = current_;
    skipWhitespace();
    if (isAtEnd())
      break;
    skipComment();
    if (isAtEnd())
      break;
    start_ = current_;
    Token token = lexToken();
    tokens.push_back(token);
  }
  tokens.push_back(makeToken(TokenType::EOF_TOKEN));
  return tokens;
}

void Lexer::advance() {
  if (!isAtEnd()) {
    if (source_[current_] == '\n') {
      line_++;
      column_ = 1;
    } else {
      column_++;
    }
    current_++;
  }
}

char Lexer::peek() const {
  if (isAtEnd())
    return '\0';
  return source_[current_];
}

char Lexer::peekNext() const {
  if (current_ + 1 >= source_.length())
    return '\0';
  return source_[current_ + 1];
}

bool Lexer::isAtEnd() const { return current_ >= source_.length(); }

Token Lexer::makeToken(TokenType type, const std::string &value) {
  std::string text =
      value.empty() ? source_.substr(start_, current_ - start_) : value;
  return Token(type, text, line_, column_ - static_cast<int>(text.length()));
}

void Lexer::skipWhitespace() {
  while (!isAtEnd()) {
    char c = peek();
    if (c == ' ' || c == '\r' || c == '\n' || c == '\t') {
      advance();
    } else if (c == '/') {
      if (peekNext() == '/') {
        while (!isAtEnd() && peek() != '\n')
          advance();
      } else {
        break;
      }
    } else {
      break;
    }
  }
}

void Lexer::skipComment() {
  if (peek() == '/' && peekNext() == '/') {
    while (!isAtEnd() && peek() != '\n')
      advance();
  }
}

Token Lexer::lexToken() {
  char c = peek();

  if (std::isdigit(c))
    return lexNumber();
  if (std::isalpha(c) || c == '_')
    return lexIdentifier();

  switch (c) {
  case '+':
    advance();
    return makeToken(TokenType::PLUS);
  case '-':
    advance();
    return makeToken(TokenType::MINUS);
  case '*':
    advance();
    return makeToken(TokenType::STAR);
  case '/':
    advance();
    return makeToken(TokenType::SLASH);
  case '%':
    advance();
    return makeToken(TokenType::PERCENT);
  case '(':
    advance();
    return makeToken(TokenType::LPAREN);
  case ')':
    advance();
    return makeToken(TokenType::RPAREN);
  case '{':
    advance();
    return makeToken(TokenType::LBRACE);
  case '}':
    advance();
    return makeToken(TokenType::RBRACE);
  case '[':
    advance();
    return makeToken(TokenType::LBRACKET);
  case ']':
    advance();
    return makeToken(TokenType::RBRACKET);
  case ';':
    advance();
    return makeToken(TokenType::SEMICOLON);
  case ',':
    advance();
    return makeToken(TokenType::COMMA);
  case '.':
    advance();
    return makeToken(TokenType::DOT);
  case ':':
    advance();
    return makeToken(TokenType::COLON);
  case '"':
    return lexString();
  }

  advance();
  return makeToken(TokenType::ERROR);
}

Token Lexer::lexIdentifier() {
  while (std::isalnum(peek()) || peek() == '_')
    advance();
  std::string text = source_.substr(start_, current_ - start_);
  auto it = keywords.find(text);
  TokenType type = (it != keywords.end()) ? it->second : TokenType::IDENTIFIER;
  return Token(type, text, line_, column_ - static_cast<int>(text.length()));
}

Token Lexer::lexNumber() {
  while (std::isdigit(peek()))
    advance();
  if (peek() == '.' && std::isdigit(peekNext())) {
    advance();
    while (std::isdigit(peek()))
      advance();
    return makeToken(TokenType::DOUBLE);
  }
  return makeToken(TokenType::INTEGER);
}

Token Lexer::lexString() {
  advance();
  while (!isAtEnd() && peek() != '"') {
    if (peek() == '\\' && peekNext() == '"')
      advance();
    advance();
  }
  if (isAtEnd())
    return makeToken(TokenType::ERROR);
  advance();
  std::string text = source_.substr(start_ + 1, current_ - start_ - 2);
  return makeToken(TokenType::STRING, text);
}

} // namespace compiler
