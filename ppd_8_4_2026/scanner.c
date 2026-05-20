#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>
#include "scanner.h"

TokenType Token;
int Num;
char Id[MAX_IDENT_LEN + 1];

FILE *f;
int ch;
int lineNo;
int colNo;
int tokenLine;
int tokenCol;

Keyword keywords[KEYWORDS_COUNT] = {
	{"BEGIN", KW_BEGIN},
	{"CALL", KW_CALL},
	{"CONST", KW_CONST},
	{"DO", KW_DO},
	{"ELSE", KW_ELSE},
	{"END", KW_END},
	{"FOR", KW_FOR},
	{"IF", KW_IF},
	{"ODD", KW_ODD},
	{"PROCEDURE", KW_PROCEDURE},
	{"PROGRAM", KW_PROGRAM},
	{"THEN", KW_THEN},
	{"TO", KW_TO},
	{"VAR", KW_VAR},
	{"WHILE", KW_WHILE}
};

char TabToken[][10] = {
	"NONE", "IDENT", "NUMBER",
	"BEGIN", "CALL", "CONST", "DO", "ELSE", "END", "FOR", "IF",
	"ODD", "PROCEDURE", "PROGRAM", "THEN", "TO", "VAR", "WHILE",
	"PLUS", "MINUS", "TIMES", "SLASH", "EQU", "NEQ", "LSS",
	"LEQ", "GTR", "GEQ", "PERCENT", "LPARENT", "RPARENT",
	"LBRACK", "RBRACK", "PERIOD", "COMMA", "SEMICOLON", "ASSIGN"
};

int initScanner(const char *filename) {
	f = fopen(filename, "rt");
	if (f == NULL) {
		return 0;
	}
	ch = ' ';
	lineNo = 1;
	colNo = 0;
	tokenLine = 1;
	tokenCol = 0;
	return 1;
}

void closeScanner(void) {
	if (f != NULL) {
		fclose(f);
		f = NULL;
	}
}

TokenType checkKeyword(char *str) {
	int i;
	for (i = 0; i < KEYWORDS_COUNT; i++) {
		if (strcmp(str, keywords[i].string) == 0) {
			return keywords[i].Token;
		}
	}
	return TK_IDENT;
}

int getCh(void) {
	int c = fgetc(f);
	if (c == EOF) {
		return EOF;
	}
	if (c == '\n') {
		lineNo++;
		colNo = 0;
	} else {
		colNo++;
	}
	return toupper((unsigned char)c);
}

TokenType getToken(void) {
	while (ch != EOF && isspace((unsigned char)ch)) {
		ch = getCh();
	}

	tokenLine = lineNo;
	tokenCol = colNo;

	if (ch == EOF) {
		return TK_NONE;
	}

	if (isalpha((unsigned char)ch)) {
		int i = 0;
		while (ch != EOF && (isalpha((unsigned char)ch) || isdigit((unsigned char)ch))) {
			if (i < MAX_IDENT_LEN) {
				Id[i++] = ch;
			}
			ch = getCh();
		}
		Id[i] = '\0';
		return checkKeyword(Id);
	} else if (isdigit((unsigned char)ch)) {
		Num = 0;
		int len = 0;
		while (ch != EOF && isdigit((unsigned char)ch)) {
			Num = Num * 10 + (ch - '0');
			len++;
			ch = getCh();
		}
		if (len > MAX_NUMBER_LEN) {
			printf("Invalid number length at line %d, column %d\n", tokenLine, tokenCol);
			exit(1);
		}
		return TK_NUMBER;
	} else if (ch == ':') {
		ch = getCh();
		if (ch == '=') {
			ch = getCh();
			return SB_ASSIGN;
		}
		return TK_NONE;
	} else {
		TokenType tk = TK_NONE;
		switch (ch) {
		case '+': tk = SB_PLUS; break;
		case '-': tk = SB_MINUS; break;
		case '*': tk = SB_TIMES; break;
		case '/': tk = SB_SLASH; break;
		case '%': tk = SB_PERCENT; break;
		case '=': tk = SB_EQU; break;
		case '<':
			ch = getCh();
			if (ch == '=') {
				tk = SB_LEQ;
			} else if (ch == '>') {
				tk = SB_NEQ;
			} else {
				return SB_LSS;
			}
			break;
		case '>':
			ch = getCh();
			if (ch == '=') {
				tk = SB_GEQ;
			} else {
				return SB_GTR;
			}
			break;
		case '(': tk = SB_LPARENT; break;
		case ')': tk = SB_RPARENT; break;
		case '[': tk = SB_LBRACK; break;
		case ']': tk = SB_RBRACK; break;
		case '.': tk = SB_PERIOD; break;
		case ',': tk = SB_COMMA; break;
		case ';': tk = SB_SEMICOLON; break;
		default: tk = TK_NONE; break;
		}
		ch = getCh();
		return tk;
	}
}

void compile(char *filename) {
	if (!initScanner(filename)) {
		printf("File %s not found", filename);
	} else {
		do {
			Token = getToken();
			printf(" %s", TabToken[Token]);
			if (Token == TK_IDENT) {
				printf("(%s) \n", Id);
			} else if (Token == TK_NUMBER) {
				printf("(%d) \n", Num);
			} else {
				printf("\n");
			}
		} while (Token != TK_NONE);
	}
	closeScanner();
}
