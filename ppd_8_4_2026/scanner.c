#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "scanner.h"
#include <stdlib.h>
#define	MAX_NUMBER_LEN   6
#define MAX_IDENT_LEN   10
#define KEYWORDS_COUNT  15
TokenType Token;
int		  Num;
char	  Id[MAX_IDENT_LEN + 1];

FILE * f;
char ch;

TokenType checkKeyword(char * str){
	int i;
	for(i = 0; i < KEYWORDS_COUNT; i++){
		if(strcmp(str, keywords[i].string) == 0)
			return keywords[i].Token;
	}
	return TK_IDENT;
}

char getCh(){
  return toupper(fgetc(f));
}

TokenType getToken(){
	while((ch==' ') || ch=='\n' || (ch=='\t')) ch = getCh(); // bỏ khoảng trắng

	if( isalpha(ch)){		// bắt đầu là một chữ cái
		int i = 0;
		while(isalpha(ch) || isdigit(ch)){
			if(i < MAX_IDENT_LEN)
				Id[i++] = ch;
			ch = getCh();
		}
		Id[i] = '\0';
		return checkKeyword(Id);

	}
    else if( isdigit(ch)){  // bắt đầu là một chữ số
		Num = 0;
		int len = 0;
		while(isdigit(ch)){
			Num = Num * 10 + (ch - '0');
			len++;
			ch = getCh();
		}
		if(len > MAX_NUMBER_LEN){

            printf("ko hop le\n");
            exit(1);
        }
return TK_NUMBER;
	} 
    else if (ch == ':') {  
		ch = getCh();
		if(ch == '='){
			ch = getCh();
			return SB_ASSIGN;
		} else {
			return TK_NONE;
		}
	} else {
		// Xử lý các ký tự đặc biệt 
		TokenType tk = TK_NONE;
		switch(ch){
			case '+': tk = SB_PLUS;      break;
			case '-': tk = SB_MINUS;     break;
			case '*': tk = SB_TIMES;     break;
			case '/': tk = SB_SLASH;     break;
			case '%': tk = SB_PERCENT;   break;
			case '=': tk = SB_EQU;       break;
			case '<':
				ch = getCh();
				if(ch == '=') { tk = SB_LEQ; }
				else if(ch == '>') { tk = SB_NEQ; }
				else { return SB_LSS; }
				break;
			case '>':
				ch = getCh();
				if(ch == '=') { tk = SB_GEQ; }
				else { return SB_GTR; }
				break;
			case '(': tk = SB_LPARENT;   break;
			case ')': tk = SB_RPARENT;   break;
			case '[': tk = SB_LBRACK;    break;
			case ']': tk = SB_RBRACK;    break;
			case '.': tk = SB_PERIOD;    break;
			case ',': tk = SB_COMMA;     break;
			case ';': tk = SB_SEMICOLON; break;
			default:  tk = TK_NONE;      break;
		}
		ch = getCh();
		return tk;
	}
}


void compile(char * filename){
  	if((f = fopen(filename,"rt")) == NULL) printf("File %s not found",filename);
  	else{
		ch =' ';
		do{
		 	Token = getToken();
			printf(" %s",TabToken[Token]);
			if(Token == TK_IDENT) printf("(%s) \n",Id);
			else if(Token == TK_NUMBER) printf("(%d) \n",Num);
			else printf("\n");
		}while(Token != TK_NONE);
	}
  fclose(f);
}