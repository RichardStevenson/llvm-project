//===-- fr_main.c - driver for fr.c, built by the reference compiler ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
#include "harness.h"
int fr_big(int n);
int fr_args(int a, int b, int c, int d, int e, int f, int g, int h);
int fr_call(int n);
int fr_vla(int n);
int fr_rec(int n);
int fr_keep(int a, int b);
long long fr_ll(int n, long long y);
int ext(int x) { return x * 2654435 + 12345; }
int ext8(int a, int b, int c, int d, int e, int f, int g, int h) {
  return a + b * 3 + c * 5 + d * 7 + e * 11 + f * 13 + g * 17 + h * 19; }
static char *last;
/* Each recursion level of fr_rec must have a frame of its own, above the last. */
int note(char *p) { int up = !last || p > last + 69999; last = p; return up; }
int main(void) { long long x;
  report(1, fr_big(7));
  report(2, fr_args(1, 2, 3, 4, 5, 6, 7, 8));
  report(3, fr_call(123));
  report(4, fr_vla(50));
  report(5, fr_rec(3));
  report(6, fr_keep(11, 22));
  x = fr_ll(77, 0x12345678LL);
  report(7, (unsigned)x); report(8, (unsigned)(x >> 32));
  return 0; }
