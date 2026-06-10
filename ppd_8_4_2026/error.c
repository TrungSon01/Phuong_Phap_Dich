#include <stdio.h>
#include "scanner.h"
#include "error.h"

static int errorCount;

static void currentTokenText(char *buffer, int size) {
	if (Token == TK_IDENT) {
		snprintf(buffer, size, "%s(%s)", TabToken[Token], Id);
	} else if (Token == TK_NUMBER) {
		snprintf(buffer, size, "%s(%d)", TabToken[Token], Num);
	} else {
		snprintf(buffer, size, "%s", TabToken[Token]);
	}
}

void resetErrorCount(void) {
	errorCount = 0;
}

int getErrorCount(void) {
	return errorCount;
}

void error(const char msg[]) {
	char token[64];
	currentTokenText(token, sizeof(token));
	fprintf(stderr, "Syntax error at line %d, column %d: %s. Current token: %s\n",
		tokenLine, tokenCol, msg, token);
	errorCount++;
}

void addSemanticError(int line, int col, const char msg[]) {
	fprintf(stderr, "Semantic error at line %d, column %d: %s\n", line, col, msg);
	errorCount++;
}
