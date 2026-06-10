#ifndef PARSER_H
#define PARSER_H

void error(const char msg[]);
int getErrorCount(void);
void program(void);
void block(void);
void statement(void);
void condition(void);
void expression(void);
void term(void);
void factor(void);

#endif
