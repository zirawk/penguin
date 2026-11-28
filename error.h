#ifndef ERROR_H
#define ERROR_H

#include "Token.h"
#include <string_view>

extern bool has_error;

struct Error {
    Token token;
    std::string message;
};

struct ParseError : Error {};
struct RuntimeError : Error {};

void error(int line, std::string_view message);
void error(const Token &token, std::string_view message);
void error(const Error &e);

#endif // ERROR_H
