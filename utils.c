/*
 * utils.c
 *
 * Utility functions
 *
 */

#include    <stdio.h>
#include    <stdarg.h>

#include    "utils.h"

/*
 * print_err()
 *
 * Print formatted message to stderr
 * 
 * Param:  String and print format, printf() style
 * Return: Error code or total number of characters written
 *
 */
int print_err(const char* err_string, ...)
{
    va_list     va;
    int         result;

    va_start(va, err_string);
    result = vfprintf(stderr, err_string, va);
    va_end(va);
    return result;
}

/*
 * print_out()
 *
 * Print formatted message to stdout
 * 
 * Param:  String and print format, printf() style
 * Return: Error code or total number of characters written
 *
 */
int print_out(const char* out_string, ...)
{
    va_list     va;
    int         result;

    va_start(va, out_string);
    result = vfprintf(stdout, out_string, va);
    va_end(va);
    return result;
}