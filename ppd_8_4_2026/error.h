#ifndef ERROR_H
#define ERROR_H

void resetErrorCount(void);
int getErrorCount(void);
void error(const char msg[]);
void addSemanticError(int line, int col, const char msg[]);

#endif
