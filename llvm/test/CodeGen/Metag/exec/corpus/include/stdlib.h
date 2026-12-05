/* stdlib.h - the few declarations self-checking C tests use
 *
 * Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
 * See https://llvm.org/LICENSE.txt for license information.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#ifndef CORPUS_STDLIB_H
#define CORPUS_STDLIB_H
#include <stddef.h>
#define EXIT_SUCCESS 0
#define EXIT_FAILURE 1
#define RAND_MAX 32767
void abort(void) __attribute__((noreturn));
void exit(int code) __attribute__((noreturn));
void *malloc(size_t n);
void *calloc(size_t n, size_t m);
void *realloc(void *p, size_t n);
void free(void *p);
int abs(int x);
long labs(long x);
int rand(void);
void srand(unsigned seed);
int atoi(const char *s);
#endif
