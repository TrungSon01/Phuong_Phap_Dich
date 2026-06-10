#include "parser.h"
#include "scanner.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_SYMBOLS 256
#define MAX_SCOPES 32

typedef enum {
	OBJ_CONST,
	OBJ_VAR,
	OBJ_ARRAY,
	OBJ_PROC
} ObjectKind;

typedef enum {
	TYPE_ERROR,
	TYPE_INT,
	TYPE_VOID
} DataType;

typedef struct {
	char name[MAX_IDENT_LEN + 1];
	ObjectKind kind;
	int value;
	int size;
	int level;
} Symbol;

static Symbol symTable[MAX_SYMBOLS];
static int symCount;
static int scopeStart[MAX_SCOPES];
static int currentLevel;
static int errorCount;

static DataType parseExpression(void);
static DataType parseTerm(void);
static DataType parseFactor(void);

static const char *kindName(ObjectKind kind) {
	switch (kind) {
	case OBJ_CONST: return "constant";
	case OBJ_VAR: return "variable";
	case OBJ_ARRAY: return "array";
	case OBJ_PROC: return "procedure";
	default: return "unknown";
	}
}

static void currentTokenText(char *buffer, int size) {
	if (Token == TK_IDENT) {
		snprintf(buffer, size, "%s(%s)", TabToken[Token], Id);
	} else if (Token == TK_NUMBER) {
		snprintf(buffer, size, "%s(%d)", TabToken[Token], Num);
	} else {
		snprintf(buffer, size, "%s", TabToken[Token]);
	}
}

static void addErrorAt(const char *phase, int line, int col, const char msg[]) {
	fprintf(stderr, "%s error at line %d, column %d: %s\n", phase, line, col, msg);
	errorCount++;
}

static void addSemanticError(int line, int col, const char msg[]) {
	addErrorAt("Semantic", line, col, msg);
}

void error(const char msg[]) {
	char token[64];
	currentTokenText(token, sizeof(token));
	fprintf(stderr, "Syntax error at line %d, column %d: %s. Current token: %s\n",
		tokenLine, tokenCol, msg, token);
	errorCount++;
}

int getErrorCount(void) {
	return errorCount;
}

static void expected(TokenType expectedToken, const char msg[]) {
	char buffer[160];
	if (msg != NULL) {
		snprintf(buffer, sizeof(buffer), "%s", msg);
	} else {
		snprintf(buffer, sizeof(buffer), "expected %s", TabToken[expectedToken]);
	}
	error(buffer);
}

static void nextToken(void) {
	Token = getToken();
}

static int eat(TokenType expectedToken, const char msg[]) {
	if (Token == expectedToken) {
		nextToken();
		return 1;
	}
	expected(expectedToken, msg);
	return 0;
}

static int isRelOp(TokenType token) {
	return token == SB_EQU || token == SB_NEQ || token == SB_LSS ||
		token == SB_LEQ || token == SB_GTR || token == SB_GEQ;
}

static int isStatementStart(TokenType token) {
	return token == TK_IDENT || token == KW_CALL || token == KW_BEGIN ||
		token == KW_IF || token == KW_WHILE || token == KW_FOR;
}

static int isStatementFollow(TokenType token) {
	return token == SB_SEMICOLON || token == KW_END || token == KW_ELSE ||
		token == SB_PERIOD || token == TK_NONE;
}

static int isExpressionStop(TokenType token) {
	return token == SB_SEMICOLON || token == KW_END || token == KW_ELSE ||
		token == KW_THEN || token == KW_DO || token == KW_TO ||
		token == SB_RPARENT || token == SB_RBRACK || token == SB_COMMA ||
		token == SB_PERIOD || token == TK_NONE;
}

static void initSemantic(void) {
	symCount = 0;
	currentLevel = 0;
	scopeStart[0] = 0;
	errorCount = 0;
}

static void enterScope(void) {
	if (currentLevel + 1 >= MAX_SCOPES) {
		addSemanticError(tokenLine, tokenCol, "too many nested procedure scopes");
		return;
	}
	currentLevel++;
	scopeStart[currentLevel] = symCount;
}

static void exitScope(void) {
	if (currentLevel > 0) {
		symCount = scopeStart[currentLevel];
		currentLevel--;
	}
}

static int lookupCurrentScope(const char name[]) {
	int i;
	for (i = symCount - 1; i >= scopeStart[currentLevel]; i--) {
		if (strcmp(symTable[i].name, name) == 0) {
			return i;
		}
	}
	return -1;
}

static int lookupSymbol(const char name[]) {
	int i;
	for (i = symCount - 1; i >= 0; i--) {
		if (strcmp(symTable[i].name, name) == 0) {
			return i;
		}
	}
	return -1;
}

static int enterSymbol(const char name[], ObjectKind kind, int value, int size, int line, int col) {
	char msg[180];
	if (lookupCurrentScope(name) >= 0) {
		snprintf(msg, sizeof(msg), "identifier '%s' is already declared in this scope", name);
		addSemanticError(line, col, msg);
		return -1;
	}
	if (symCount >= MAX_SYMBOLS) {
		addSemanticError(line, col, "symbol table is full");
		return -1;
	}
	strcpy(symTable[symCount].name, name);
	symTable[symCount].kind = kind;
	symTable[symCount].value = value;
	symTable[symCount].size = size;
	symTable[symCount].level = currentLevel;
	return symCount++;
}

static int requireDeclared(const char name[], int line, int col) {
	char msg[180];
	int idx = lookupSymbol(name);
	if (idx < 0) {
		snprintf(msg, sizeof(msg), "identifier '%s' has not been declared", name);
		addSemanticError(line, col, msg);
	}
	return idx;
}

static DataType parseIndexIfPresent(int symIndex, const char name[], int line, int col, int *hasIndex) {
	char msg[200];
	*hasIndex = 0;
	if (Token != SB_LBRACK) {
		return TYPE_VOID;
	}

	*hasIndex = 1;
	eat(SB_LBRACK, "missing '[' before array index");
	if (parseExpression() != TYPE_INT) {
		snprintf(msg, sizeof(msg), "array index of '%s' must be an integer expression", name);
		addSemanticError(line, col, msg);
	}
	eat(SB_RBRACK, "missing ']' after array index");

	if (symIndex >= 0 && symTable[symIndex].kind != OBJ_ARRAY) {
		snprintf(msg, sizeof(msg), "identifier '%s' is %s, not an array, so it cannot be indexed",
			name, kindName(symTable[symIndex].kind));
		addSemanticError(line, col, msg);
	}
	return TYPE_INT;
}

static void declareConst(void) {
	char name[MAX_IDENT_LEN + 1] = "";
	int line = tokenLine;
	int col = tokenCol;
	int value = 0;
	int hasName = 0;

	if (Token == TK_IDENT) {
		strcpy(name, Id);
		hasName = 1;
		eat(TK_IDENT, NULL);
	} else {
		eat(TK_IDENT, "missing constant name after CONST");
	}

	eat(SB_EQU, "missing '=' in constant declaration");

	if (Token == TK_NUMBER) {
		value = Num;
		eat(TK_NUMBER, NULL);
	} else {
		eat(TK_NUMBER, "missing numeric value in constant declaration");
	}

	if (hasName) {
		enterSymbol(name, OBJ_CONST, value, 0, line, col);
	}
}

static void declareVariable(void) {
	char name[MAX_IDENT_LEN + 1] = "";
	char msg[180];
	ObjectKind kind = OBJ_VAR;
	int size = 1;
	int line = tokenLine;
	int col = tokenCol;
	int hasName = 0;

	if (Token == TK_IDENT) {
		strcpy(name, Id);
		hasName = 1;
		eat(TK_IDENT, NULL);
	} else {
		eat(TK_IDENT, "missing variable name after VAR");
	}

	if (Token == SB_LBRACK) {
		kind = OBJ_ARRAY;
		eat(SB_LBRACK, NULL);
		if (Token == TK_NUMBER) {
			size = Num;
			if (size <= 0) {
				snprintf(msg, sizeof(msg), "array '%s' must have a positive size", name);
				addSemanticError(line, col, msg);
			}
			eat(TK_NUMBER, NULL);
		} else {
			eat(TK_NUMBER, "missing array size inside '[' and ']'");
		}
		eat(SB_RBRACK, "missing ']' after array size");
	}

	if (hasName) {
		enterSymbol(name, kind, 0, size, line, col);
	}
}

static void declareProcedure(void) {
	char name[MAX_IDENT_LEN + 1] = "";
	int line = tokenLine;
	int col = tokenCol;
	int hasName = 0;

	eat(KW_PROCEDURE, NULL);
	if (Token == TK_IDENT) {
		strcpy(name, Id);
		hasName = 1;
		eat(TK_IDENT, NULL);
	} else {
		eat(TK_IDENT, "missing procedure name after PROCEDURE");
	}

	if (hasName) {
		enterSymbol(name, OBJ_PROC, 0, 0, line, col);
	}

	eat(SB_SEMICOLON, "missing ';' after procedure header");
	enterScope();
	block();
	exitScope();
	eat(SB_SEMICOLON, "missing ';' after procedure block");
}

void program(void) {
	initSemantic();

	eat(KW_PROGRAM, "missing PROGRAM keyword at the beginning of program");
	eat(TK_IDENT, "missing program name after PROGRAM");
	eat(SB_SEMICOLON, "missing ';' after program name");
	block();
	eat(SB_PERIOD, "missing '.' at the end of program");

	if (Token != TK_NONE) {
		error("unexpected token after program end");
		while (Token != TK_NONE) {
			nextToken();
		}
	}
}

void block(void) {
	if (Token == KW_CONST) {
		eat(KW_CONST, NULL);
		declareConst();
		while (Token == SB_COMMA) {
			eat(SB_COMMA, NULL);
			declareConst();
		}
		eat(SB_SEMICOLON, "missing ';' after CONST declaration");
	}

	if (Token == KW_VAR) {
		eat(KW_VAR, NULL);
		declareVariable();
		while (Token == SB_COMMA) {
			eat(SB_COMMA, NULL);
			declareVariable();
		}
		eat(SB_SEMICOLON, "missing ';' after VAR declaration");
	}

	while (Token == KW_PROCEDURE) {
		declareProcedure();
	}

	statement();
}

void statement(void) {
	char name[MAX_IDENT_LEN + 1];
	char msg[220];
	int idx;
	int line;
	int col;
	int hasIndex;
	DataType exprType;

	if (Token == TK_IDENT) {
		strcpy(name, Id);
		line = tokenLine;
		col = tokenCol;
		idx = requireDeclared(name, line, col);
		eat(TK_IDENT, NULL);
		parseIndexIfPresent(idx, name, line, col, &hasIndex);

		if (idx >= 0) {
			if (symTable[idx].kind == OBJ_CONST) {
				snprintf(msg, sizeof(msg), "cannot assign to constant '%s'", name);
				addSemanticError(line, col, msg);
			} else if (symTable[idx].kind == OBJ_PROC) {
				snprintf(msg, sizeof(msg), "cannot assign to procedure '%s'", name);
				addSemanticError(line, col, msg);
			} else if (symTable[idx].kind == OBJ_ARRAY && !hasIndex) {
				snprintf(msg, sizeof(msg), "array '%s' must be assigned through an indexed element, for example %s[...]", name, name);
				addSemanticError(line, col, msg);
			}
		}

		eat(SB_ASSIGN, "missing ':=' in assignment statement");
		exprType = parseExpression();
		if (exprType != TYPE_INT && exprType != TYPE_ERROR) {
			snprintf(msg, sizeof(msg), "right side of assignment to '%s' must be integer", name);
			addSemanticError(line, col, msg);
		}
	} else if (Token == KW_CALL) {
		eat(KW_CALL, NULL);
		line = tokenLine;
		col = tokenCol;
		if (Token == TK_IDENT) {
			strcpy(name, Id);
			idx = requireDeclared(name, line, col);
			if (idx >= 0 && symTable[idx].kind != OBJ_PROC) {
				snprintf(msg, sizeof(msg), "CALL expects a procedure, but '%s' is %s",
					name, kindName(symTable[idx].kind));
				addSemanticError(line, col, msg);
			}
			eat(TK_IDENT, NULL);
		} else {
			eat(TK_IDENT, "missing procedure name after CALL");
		}

		if (Token == SB_LPARENT) {
			eat(SB_LPARENT, NULL);
			if (Token != SB_RPARENT) {
				parseExpression();
				while (Token == SB_COMMA) {
					eat(SB_COMMA, NULL);
					parseExpression();
				}
			}
			eat(SB_RPARENT, "missing ')' after CALL argument list");
		}
	} else if (Token == KW_BEGIN) {
		eat(KW_BEGIN, NULL);
		statement();
		while (Token == SB_SEMICOLON || isStatementStart(Token)) {
			if (Token == SB_SEMICOLON) {
				eat(SB_SEMICOLON, NULL);
			} else {
				error("missing ';' between statements in BEGIN...END");
			}
			statement();
		}
		eat(KW_END, "missing END keyword to close BEGIN block");
	} else if (Token == KW_IF) {
		eat(KW_IF, NULL);
		condition();
		eat(KW_THEN, "missing THEN after IF condition");
		statement();
		if (Token == KW_ELSE) {
			eat(KW_ELSE, NULL);
			statement();
		}
	} else if (Token == KW_WHILE) {
		eat(KW_WHILE, NULL);
		condition();
		eat(KW_DO, "missing DO after WHILE condition");
		statement();
	} else if (Token == KW_FOR) {
		eat(KW_FOR, NULL);
		line = tokenLine;
		col = tokenCol;
		if (Token == TK_IDENT) {
			strcpy(name, Id);
			idx = requireDeclared(name, line, col);
			if (idx >= 0 && symTable[idx].kind != OBJ_VAR) {
				snprintf(msg, sizeof(msg), "FOR control identifier '%s' must be a scalar variable, but it is %s",
					name, kindName(symTable[idx].kind));
				addSemanticError(line, col, msg);
			}
			eat(TK_IDENT, NULL);
		} else {
			eat(TK_IDENT, "missing control variable after FOR");
		}
		eat(SB_ASSIGN, "missing ':=' after FOR control variable");
		parseExpression();
		eat(KW_TO, "missing TO in FOR statement");
		parseExpression();
		eat(KW_DO, "missing DO in FOR statement");
		statement();
	} else if (!isStatementFollow(Token)) {
		error("token cannot start a statement");
		nextToken();
	}
}

void condition(void) {
	DataType leftType;
	DataType rightType;

	if (Token == KW_ODD) {
		eat(KW_ODD, NULL);
		if (parseExpression() != TYPE_INT) {
			addSemanticError(tokenLine, tokenCol, "ODD requires an integer expression");
		}
	} else {
		leftType = parseExpression();
		if (isRelOp(Token)) {
			eat(Token, NULL);
		} else {
			error("missing relational operator in condition (=, <>, <, <=, >, >=)");
		}
		rightType = parseExpression();
		if (leftType != TYPE_ERROR && rightType != TYPE_ERROR &&
				(leftType != TYPE_INT || rightType != TYPE_INT)) {
			addSemanticError(tokenLine, tokenCol, "relational operators require integer expressions");
		}
	}
}

static DataType parseExpression(void) {
	DataType type;
	DataType rightType;

	if (Token == SB_PLUS || Token == SB_MINUS) {
		eat(Token, NULL);
	}
	type = parseTerm();
	while (Token == SB_PLUS || Token == SB_MINUS) {
		eat(Token, NULL);
		rightType = parseTerm();
		if (type != TYPE_ERROR && rightType != TYPE_ERROR) {
			type = TYPE_INT;
		} else {
			type = TYPE_ERROR;
		}
	}
	return type;
}

void expression(void) {
	parseExpression();
}

static DataType parseTerm(void) {
	DataType type = parseFactor();
	DataType rightType;
	TokenType op;

	while (Token == SB_TIMES || Token == SB_SLASH || Token == SB_PERCENT) {
		op = Token;
		eat(Token, NULL);
		rightType = parseFactor();
		if (type != TYPE_INT || rightType != TYPE_INT) {
			if (type != TYPE_ERROR && rightType != TYPE_ERROR) {
				if (op == SB_PERCENT) {
					addSemanticError(tokenLine, tokenCol, "operator '%' requires integer operands");
				} else {
					addSemanticError(tokenLine, tokenCol, "arithmetic operator requires integer operands");
				}
			}
			type = TYPE_ERROR;
		} else {
			type = TYPE_INT;
		}
	}
	return type;
}

void term(void) {
	parseTerm();
}

static DataType parseFactor(void) {
	char name[MAX_IDENT_LEN + 1];
	char msg[220];
	int idx;
	int line;
	int col;
	int hasIndex;

	if (Token == TK_IDENT) {
		strcpy(name, Id);
		line = tokenLine;
		col = tokenCol;
		idx = requireDeclared(name, line, col);
		eat(TK_IDENT, NULL);
		parseIndexIfPresent(idx, name, line, col, &hasIndex);

		if (idx < 0) {
			return TYPE_ERROR;
		}
		if (symTable[idx].kind == OBJ_PROC) {
			snprintf(msg, sizeof(msg), "procedure '%s' cannot be used as an expression", name);
			addSemanticError(line, col, msg);
			return TYPE_ERROR;
		}
		if (symTable[idx].kind == OBJ_CONST && hasIndex) {
			snprintf(msg, sizeof(msg), "constant '%s' cannot be indexed", name);
			addSemanticError(line, col, msg);
			return TYPE_ERROR;
		}
		if (symTable[idx].kind == OBJ_VAR && hasIndex) {
			return TYPE_ERROR;
		}
		if (symTable[idx].kind == OBJ_ARRAY && !hasIndex) {
			snprintf(msg, sizeof(msg), "array '%s' must be used with an index in an expression, for example %s[...]", name, name);
			addSemanticError(line, col, msg);
			return TYPE_ERROR;
		}
		return TYPE_INT;
	} else if (Token == TK_NUMBER) {
		eat(TK_NUMBER, NULL);
		return TYPE_INT;
	} else if (Token == SB_LPARENT) {
		DataType type;
		eat(SB_LPARENT, NULL);
		type = parseExpression();
		eat(SB_RPARENT, "missing ')' after expression");
		return type;
	} else {
		error("missing factor: expected identifier, number, or '(' expression ')'");
		if (!isExpressionStop(Token)) {
			nextToken();
		}
		return TYPE_ERROR;
	}
}

void factor(void) {
	parseFactor();
}
