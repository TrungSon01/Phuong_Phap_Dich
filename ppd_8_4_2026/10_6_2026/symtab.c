#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "symtab.h"
#include "error.h"

/* ------------------------------------------------------------------ */
/*  Biến toàn cục                                                      */
/* ------------------------------------------------------------------ */
Symbol symStack[SYMTAB_SIZE];
int    symTop      = 0;   /* đỉnh stack: số phần tử đang có           */
int    currentLevel = 0;  /* mức lồng nhau hiện tại                   */

/* ------------------------------------------------------------------ */
void symInit(void) {
    symTop       = 0;
    currentLevel = 0;
}

/* ------------------------------------------------------------------ */
/*  Vào một scope mới – trả về Tx (đỉnh stack trước khi vào)          */
/* ------------------------------------------------------------------ */
int symEnterScope(void) {
    currentLevel++;
    return symTop;   /* Tx: caller lưu lại để dùng khi symLeaveScope  */
}

/* ------------------------------------------------------------------ */
/*  Thoát scope – xóa tất cả symbol khai báo bên trong scope đó       */
/* ------------------------------------------------------------------ */
void symLeaveScope(int savedTop) {
    symTop = savedTop;   /* khôi phục đỉnh stack về trước khi vào scope */
    currentLevel--;
}

/* ------------------------------------------------------------------ */
/*  Thêm symbol vào bảng                                               */
/* ------------------------------------------------------------------ */
void symEnter(const char *name, ObjectKind kind, int value) {
    int i;

    /* Kiểm tra trùng tên trong cùng scope (cùng level) */
    for (i = symTop - 1; i >= 0; i--) {
        if (symStack[i].level < currentLevel) break;  /* ra khỏi scope này */
        if (strcmp(symStack[i].name, name) == 0) {
            char msg[128];
            snprintf(msg, sizeof(msg),
                "identifier '%s' already declared in this scope", name);
            error(msg);
        }
    }

    /* Kiểm tra tràn stack */
    if (symTop >= SYMTAB_SIZE) {
        error("symbol table overflow");
    }

    /* Đưa vào đỉnh stack */
    strncpy(symStack[symTop].name, name, MAX_IDENT_LEN);
    symStack[symTop].name[MAX_IDENT_LEN] = '\0';
    symStack[symTop].kind  = kind;
    symStack[symTop].value = value;
    symStack[symTop].level = currentLevel;
    symTop++;
}

/* ------------------------------------------------------------------ */
/*  Tìm kiếm từ đỉnh xuống đáy (luật phạm vi gần nhất)               */
/* ------------------------------------------------------------------ */
Symbol *symLookup(const char *name) {
    int i;
    for (i = symTop - 1; i >= 0; i--) {
        if (strcmp(symStack[i].name, name) == 0) {
            return &symStack[i];
        }
    }
    return NULL;
}

/* ------------------------------------------------------------------ */
const char *kindName(ObjectKind kind) {
    switch (kind) {
        case OBJ_CONST:     return "constant";
        case OBJ_VAR:       return "variable";
        case OBJ_PROCEDURE: return "procedure";
        default:            return "unknown";
    }
}