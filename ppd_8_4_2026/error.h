#ifndef ERROR_H
#define ERROR_H

#include "scanner.h"

void error(const char *message);
void errorExpected(TokenType expected);
void errorExpectedMessage(const char *expected);

#endif
