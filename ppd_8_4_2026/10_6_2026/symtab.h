#ifndef SYMTAB_H
#define SYMTAB_H

#include "scanner.h"

/* ------------------------------------------------------------------ */
/*  Kiểu đối tượng trong bảng ký hiệu                                 */
/* ------------------------------------------------------------------ */
typedef enum {
    OBJ_CONST,      /* hằng số  – CONST x = 5                */
    OBJ_VAR,        /* biến     – VAR x                       */
    OBJ_PROCEDURE   /* thủ tục  – PROCEDURE p                 */
} ObjectKind;

/* ------------------------------------------------------------------ */
/*  Một phần tử trong bảng ký hiệu (một ô của stack)                  */
/* ------------------------------------------------------------------ */
typedef struct {
    char      name[MAX_IDENT_LEN + 1]; /* tên định danh              */
    ObjectKind kind;                    /* loại: const / var / proc   */
    int        value;                   /* giá trị (chỉ dùng cho const) */
    int        level;                   /* mức lồng nhau khi khai báo */
} Symbol;

/* ------------------------------------------------------------------ */
/*  Stack bảng ký hiệu                                                 */
/* ------------------------------------------------------------------ */
#define SYMTAB_SIZE 200

extern Symbol symStack[SYMTAB_SIZE]; /* mảng stack                   */
extern int    symTop;                /* đỉnh stack (0 = rỗng)        */
extern int    currentLevel;          /* mức lồng nhau hiện tại       */

/* ------------------------------------------------------------------ */
/*  API                                                                */
/* ------------------------------------------------------------------ */

/* Khởi tạo bảng ký hiệu */
void symInit(void);

/* Tăng mức lồng (vào một procedure / program mới) – trả về Tx cũ   */
int  symEnterScope(void);

/* Giảm mức lồng (thoát khỏi scope), xóa tất cả symbol ở mức hiện tại */
void symLeaveScope(int savedTop);

/* Thêm một symbol vào bảng.
   Báo lỗi nếu tên đã khai báo trong CÙNG scope (cùng level).        */
void symEnter(const char *name, ObjectKind kind, int value);

/* Tìm kiếm từ đỉnh stack xuống đáy (luật phạm vi gần nhất).
   Trả về con trỏ tới Symbol nếu tìm thấy, NULL nếu không.           */
Symbol *symLookup(const char *name);

/* Trả về tên dễ đọc của ObjectKind */
const char *kindName(ObjectKind kind);

#endif /* SYMTAB_H */