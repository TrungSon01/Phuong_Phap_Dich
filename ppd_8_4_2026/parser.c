#include "parser.h"
#include "scanner.h"
#include "error.h"

static void nextToken(void) {
	Token = getToken();
}

static void eat(TokenType expected) {
	if (Token == expected) {
		nextToken();
	} else {
		errorExpected(expected);
	}
}

static int isRelOp(TokenType token) {
	return token == SB_EQU || token == SB_NEQ || token == SB_LSS ||
		token == SB_LEQ || token == SB_GTR || token == SB_GEQ;
}

static void indexSuffix(void) {
	if (Token == SB_LBRACK) {
		eat(SB_LBRACK);
		expression();
		eat(SB_RBRACK);
	}
}

void program(void) {
	eat(KW_PROGRAM);
	eat(TK_IDENT);
	eat(SB_SEMICOLON);
	block();
	eat(SB_PERIOD);
	if (Token != TK_NONE) {
		errorExpected(TK_NONE);
	}
}

void block(void) {
	if (Token == KW_CONST) {
		eat(KW_CONST);
		eat(TK_IDENT);
		eat(SB_EQU);
		eat(TK_NUMBER);
		while (Token == SB_COMMA) {
			eat(SB_COMMA);
			eat(TK_IDENT);
			eat(SB_EQU);
			eat(TK_NUMBER);
		}
		eat(SB_SEMICOLON);
	}

	if (Token == KW_VAR) {
		eat(KW_VAR);
		eat(TK_IDENT);
		while (Token == SB_COMMA) {
			eat(SB_COMMA);
			eat(TK_IDENT);
		}
		eat(SB_SEMICOLON);
	}

	while (Token == KW_PROCEDURE) {
		eat(KW_PROCEDURE);
		eat(TK_IDENT);
		eat(SB_SEMICOLON);
		block();
		eat(SB_SEMICOLON);
	}

	statement();
}

void statement(void) {
	if (Token == TK_IDENT) {
		eat(TK_IDENT);
		indexSuffix();
		eat(SB_ASSIGN);
		expression();
	} else if (Token == KW_CALL) {
		eat(KW_CALL);
		eat(TK_IDENT);
	} else if (Token == KW_BEGIN) {
		eat(KW_BEGIN);
		statement();
		while (Token == SB_SEMICOLON) {
			eat(SB_SEMICOLON);
			statement();
		}
		eat(KW_END);
	} else if (Token == KW_IF) {
		eat(KW_IF);
		condition();
		eat(KW_THEN);
		statement();
		if (Token == KW_ELSE) {
			eat(KW_ELSE);
			statement();
		}
	} else if (Token == KW_WHILE) {
		eat(KW_WHILE);
		condition();
		eat(KW_DO);
		statement();
	} else if (Token == KW_FOR) {
		eat(KW_FOR);
		eat(TK_IDENT);
		indexSuffix();
		eat(SB_ASSIGN);
		expression();
		eat(KW_TO);
		expression();
		eat(KW_DO);
		statement();
	}
}

void condition(void) {
	if (Token == KW_ODD) {
		eat(KW_ODD);
		expression();
	} else {
		expression();
		if (isRelOp(Token)) {
			eat(Token);
		} else {
			errorExpectedMessage("relational operator (=, <>, <, <=, >, >=)");
		}
		expression();
	}
}

void expression(void) {
	if (Token == SB_PLUS || Token == SB_MINUS) {
		eat(Token);
	}
	term();
	while (Token == SB_PLUS || Token == SB_MINUS) {
		eat(Token);
		term();
	}
}

void term(void) {
	factor();
	while (Token == SB_TIMES || Token == SB_SLASH || Token == SB_PERCENT) {
		eat(Token);
		factor();
	}
}

void factor(void) {
	if (Token == TK_IDENT) {
		eat(TK_IDENT);
		indexSuffix();
	} else if (Token == TK_NUMBER) {
		eat(TK_NUMBER);
	} else if (Token == SB_LPARENT) {
		eat(SB_LPARENT);
		expression();
		eat(SB_RPARENT);
	} else {
		errorExpectedMessage("IDENT, NUMBER, or LPARENT");
	}
}
