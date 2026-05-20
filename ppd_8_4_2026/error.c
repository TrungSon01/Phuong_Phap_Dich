#include <stdio.h>
#include <stdlib.h>
#include "error.h"
#include "scanner.h"

static const char *tokenName(TokenType token) {
	if (token >= TK_NONE && token <= SB_ASSIGN) {
		return TabToken[token];
	}
	return "UNKNOWN";
}

void error(const char *message) {
	fprintf(stderr, "Syntax error at line %d, column %d: %s. Current token: %s",
		tokenLine, tokenCol, message, tokenName(Token));
	if (Token == TK_IDENT) {
		fprintf(stderr, "(%s)", Id);
	} else if (Token == TK_NUMBER) {
		fprintf(stderr, "(%d)", Num);
	}
	fprintf(stderr, "\n");
	closeScanner();
	exit(1);
}

void errorExpected(TokenType expected) {
	char message[128];
	snprintf(message, sizeof(message), "expected %s", tokenName(expected));
	error(message);
}

void errorExpectedMessage(const char *expected) {
	char message[160];
	snprintf(message, sizeof(message), "expected %s", expected);
	error(message);
}
