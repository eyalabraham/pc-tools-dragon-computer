/*
 * tokens.h
 *
 * Dragon BASIC tokens
 * 
 * TODO: Add 'Dragon DOS' tokens
 *
 */

#ifndef __TOKENS_H__
#define __TOKENS_H__

#define     WORD_TOKENS     78
const char *reserved_words[] = 
{
    "FOR",      // 0x80
    "GO",
    "REM",
    "'",
    "ELSE",
    "IF",
    "DATA",
    "PRINT",
    "ON",
    "INPUT",
    "END",
    "NEXT",
    "DIM",
    "READ",
    "LET",
    "RUN",
    "RESTORE",  // 0x90
    "RETURN",
    "STOP",
    "POKE",
    "CONT",
    "LIST",
    "CLEAR",
    "NEW",
    "DEF",
    "CLOAD",
    "CSAVE",
    "OPEN",
    "CLOSE",
    "LLIST",
    "SET",
    "RESET",
    "CLS",      // 0xa0
    "MOTOR",
    "SOUND",
    "AUDIO",
    "EXEC",
    "SKIPF",
    "DELETE",
    "EDIT",
    "TRON",
    "TROFF",
    "LINE",
    "PCLS",
    "PSET",
    "PRESET",
    "SCREEN",
    "PCLEAR",
    "COLOR",    // 0xb0
    "CIRCLE",
    "PAINT",
    "GET",
    "PUT",
    "DRAW",
    "PCOPY",
    "PMODE",
    "PLAY",
    "DLOAD",
    "RETURN",
    "TAB(",
    "TO",
    "SUB",
    "FN",
    "THEN",
    "NOT",      // 0xc0
    "STEP",
    "OFF",
    "+",
    "-",
    "*",
    "/",
    "^",
    "AND",
    "OR",
    ">",
    "=",
    "<",
    "USING",    // 0xcd
};

#define     FUNCTION_TOKENS     34
const char *reserved_function[] = 
{
    "SNG",      // 0Xff80
    "INT",
    "ABS",
    "POS",
    "RND",
    "SQR",
    "LOG",
    "EXP",
    "SIN",
    "COS",
    "TAN",
    "ATN",
    "PEEK",
    "LEN",
    "STR$",
    "VAL",
    "ASC",      // 0xff90
    "CHR$",
    "EOF",
    "JOYSTK",
    "FIX",
    "HEX$",
    "LEFT$",
    "RIGHT$",
    "MID$",
    "POINT",
    "INKEY$",
    "MEM",
    "VARPTR",
    "INSTR",
    "TIMER",
    "PPOINT",
    "STRING$",  // 0xffa0
    "USR",      // 0xffa1
};

#endif /* __TOKENS_H__ */