#include <stdio.h>
#include "scanner.h"
#include "parser.h"
#include "error.h"

int main(int argc, char *argv[]) {
	const char *filename;

	if (argc == 1) {
		filename = "test.pl0";
	} else if (argc == 2) {
		filename = argv[1];
	} else {
		printf("Syntax error (SYNTAX: pl0.exe filename.pl0)\n\n");
		return 1;
	}

	if (!initScanner(filename)) {
		printf("File %s not found\n", filename);
		return 1;
	}

	Token = getToken();
	program();
	closeScanner();

	if (getErrorCount() == 0) {
		printf("Syntax and semantic analysis successful\n");
		return 0;
	}

	printf("Compilation failed with %d error(s)\n", getErrorCount());
	return 1;
}
