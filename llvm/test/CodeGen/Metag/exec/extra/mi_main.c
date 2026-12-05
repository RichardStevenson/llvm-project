//===-- mi_main.c - driver for mi.c, built by the reference compiler ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
#include "harness.h"
unsigned pop(unsigned), clz(unsigned), ctz(unsigned), rot(unsigned, unsigned), bsw(unsigned), sat(unsigned, unsigned), div10(unsigned);
int iabs(int), clamp(int, int, int), sdiv7(int);
struct S { int a[40]; }; void cp(struct S *d, const struct S *s);
int main(void) { unsigned x = 0x9e3779b9u, h = 0; int i; struct S a, b;
  for (i = 0; i < 200; i++) { x = x * 1664525u + 1013904223u;
    h = h * 31 + pop(x) + clz(x >> (i & 31)) * 3 + ctz(x << (i & 31)) * 5 + rot(x, i) + bsw(x) + iabs((int)x) + clamp((int)x >> 8, -1000, 1000)
        + sat(x, x >> 1) + div10(x) + sdiv7((int)x); }
  report(1, h); h = clz(0) + ctz(0) + pop(0xffffffffu); report(2, h);
  for (i = 0; i < 40; i++) a.a[i] = i * 7 + 1; cp(&b, &a); h = 0; for (i = 0; i < 40; i++) h = h * 3 + b.a[i]; report(3, h); return 0; }
