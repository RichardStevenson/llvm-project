/* libc.c - the C library subset the corpus rung links
 *
 * Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
 * See https://llvm.org/LICENSE.txt for license information.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
/* Enough of a C library for self-checking test programs: a program passes
   by returning 0 from main or calling exit(0), and fails by calling abort.
   Either way the run ends with the same marker crt0.S writes.  Output
   functions discard their text.  C89, built by the reference compiler. */

#include "harness.h"
#include <stdarg.h>
#include <stddef.h>

typedef unsigned long long u64;
typedef unsigned int u32;

static void stop(unsigned code) {
  report(0xdead0000u, code);
  for (;;)
    ;
}

void exit(int code) { stop((unsigned)code); }
void abort(void) { stop(0x0000ab07u); }

/* Strings. */
size_t strlen(const char *s) {
  const char *p = s;
  while (*p)
    p++;
  return (size_t)(p - s);
}

char *strcpy(char *d, const char *s) {
  char *r = d;
  while ((*d++ = *s++) != 0)
    ;
  return r;
}

char *strncpy(char *d, const char *s, size_t n) {
  size_t i = 0;
  for (; i < n && s[i]; i++)
    d[i] = s[i];
  for (; i < n; i++)
    d[i] = 0;
  return d;
}

char *strcat(char *d, const char *s) {
  strcpy(d + strlen(d), s);
  return d;
}

int strcmp(const char *a, const char *b) {
  while (*a && *a == *b)
    a++, b++;
  return (int)(unsigned char)*a - (int)(unsigned char)*b;
}

int strncmp(const char *a, const char *b, size_t n) {
  for (; n; n--, a++, b++) {
    if (*a != *b)
      return (int)(unsigned char)*a - (int)(unsigned char)*b;
    if (!*a)
      break;
  }
  return 0;
}

char *strchr(const char *s, int c) {
  for (;; s++) {
    if (*s == (char)c)
      return (char *)s;
    if (!*s)
      return 0;
  }
}

char *strrchr(const char *s, int c) {
  const char *r = 0;
  for (;; s++) {
    if (*s == (char)c)
      r = s;
    if (!*s)
      return (char *)r;
  }
}

int memcmp(const void *a, const void *b, size_t n) {
  const unsigned char *p = a, *q = b;
  for (; n; n--, p++, q++)
    if (*p != *q)
      return (int)*p - (int)*q;
  return 0;
}

void *memchr(const void *s, int c, size_t n) {
  const unsigned char *p = s;
  for (; n; n--, p++)
    if (*p == (unsigned char)c)
      return (void *)p;
  return 0;
}

/* The heap: blocks are never reused. */
static union {
  u64 align;
  unsigned char bytes[512 * 1024];
} arena;
static size_t arena_used;

void *malloc(size_t n) {
  size_t *p;
  n = (n + 7u) & ~(size_t)7u;
  if (arena_used + n + 8 > sizeof(arena.bytes))
    return 0;
  p = (size_t *)(arena.bytes + arena_used);
  arena_used += n + 8;
  p[0] = n;
  return p + 2;
}

void free(void *p) { (void)p; }

void *calloc(size_t n, size_t m) {
  unsigned char *p = malloc(n * m);
  size_t i;
  if (p)
    for (i = 0; i < n * m; i++)
      p[i] = 0;
  return p;
}

void *realloc(void *p, size_t n) {
  unsigned char *q = malloc(n), *o = p;
  size_t i, old;
  if (!p || !q)
    return q;
  old = ((size_t *)p)[-2];
  for (i = 0; i < n && i < old; i++)
    q[i] = o[i];
  return q;
}

/* Odds and ends. */
int abs(int x) { return x < 0 ? -x : x; }
long labs(long x) { return x < 0 ? -x : x; }

static unsigned rand_state = 1;
void srand(unsigned seed) { rand_state = seed; }
int rand(void) {
  rand_state = rand_state * 1103515245u + 12345u;
  return (int)((rand_state >> 16) & 32767u);
}

int atoi(const char *s) {
  int v = 0, neg = 0;
  while (*s == ' ')
    s++;
  if (*s == '-')
    neg = 1, s++;
  while (*s >= '0' && *s <= '9')
    v = v * 10 + (*s++ - '0');
  return neg ? -v : v;
}

/* Output goes nowhere. */
struct corpus_file {
  int unused;
};
static struct corpus_file files[3];
struct corpus_file *stdin = &files[0], *stdout = &files[1], *stderr = &files[2];

int printf(const char *f, ...) { (void)f; return 0; }
int fprintf(struct corpus_file *o, const char *f, ...) { (void)o; (void)f; return 0; }
int vprintf(const char *f, va_list ap) { (void)f; (void)ap; return 0; }
int vfprintf(struct corpus_file *o, const char *f, va_list ap) { (void)o; (void)f; (void)ap; return 0; }
int puts(const char *s) { (void)s; return 0; }
int fputs(const char *s, struct corpus_file *o) { (void)s; (void)o; return 0; }
int putchar(int c) { return c; }
int fflush(struct corpus_file *o) { (void)o; return 0; }

/* 64-bit division, one bit a turn. */
static u64 udivmod(u64 n, u64 d, u64 *rem) {
  u64 q = 0, r = 0;
  int i;
  for (i = 63; i >= 0; i--) {
    r = (r << 1) | ((n >> i) & 1);
    if (r >= d) {
      r -= d;
      q |= (u64)1 << i;
    }
  }
  if (rem)
    *rem = r;
  return q;
}

u64 __udivdi3(u64 n, u64 d) { return udivmod(n, d, 0); }

u64 __umoddi3(u64 n, u64 d) {
  u64 r;
  udivmod(n, d, &r);
  return r;
}

long long __divdi3(long long n, long long d) {
  int neg = (n < 0) != (d < 0);
  u64 q = udivmod(n < 0 ? -(u64)n : (u64)n, d < 0 ? -(u64)d : (u64)d, 0);
  return neg ? -(long long)q : (long long)q;
}

long long __moddi3(long long n, long long d) {
  u64 r;
  udivmod(n < 0 ? -(u64)n : (u64)n, d < 0 ? -(u64)d : (u64)d, &r);
  return n < 0 ? -(long long)r : (long long)r;
}
