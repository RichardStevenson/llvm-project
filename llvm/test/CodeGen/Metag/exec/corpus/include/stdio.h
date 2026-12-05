/* stdio.h - output is discarded: the tests report by returning, exit or abort
 *
 * Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
 * See https://llvm.org/LICENSE.txt for license information.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#ifndef CORPUS_STDIO_H
#define CORPUS_STDIO_H
#include <stdarg.h>
#include <stddef.h>
typedef struct corpus_file FILE;
extern FILE *stdin, *stdout, *stderr;
#define EOF (-1)
#define NULL ((void *)0)
int printf(const char *f, ...);
int fprintf(FILE *o, const char *f, ...);
int vprintf(const char *f, va_list ap);
int vfprintf(FILE *o, const char *f, va_list ap);
int puts(const char *s);
int fputs(const char *s, FILE *o);
int putchar(int c);
int fflush(FILE *o);
#endif
