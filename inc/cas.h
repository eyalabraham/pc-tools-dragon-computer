/*
 * cas.h
 *
 * CAS file parsing function
 *
 */

#ifndef __CAS_H__
#define __CAS_H__

#include    <stdio.h>

int     cas_list(FILE *cas_file, int show_errors);
int     cas_extract(FILE *cas_file, const char *file_name, int show_errors);

#endif /* __CAS_H__ */