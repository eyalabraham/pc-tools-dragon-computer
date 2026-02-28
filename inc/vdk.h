/*
 * vdk.h
 *
 * VDK disk image file parsering functions
 *
 */

#ifndef __VDK_H__
#define __VDK_H__

#include    <stdio.h>

int     vdk_list(FILE *vdk_file, int show_errors);
int     vdk_extract(FILE *vdk_file, const char *file_name, int show_errors);

#endif /* __VDK_H__ */