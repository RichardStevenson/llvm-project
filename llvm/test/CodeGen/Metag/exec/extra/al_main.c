//===-- al_main.c - driver for al.c, built by the reference compiler ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
#include "harness.h"
struct al_s { int v[5]; };
int al_vla(int n);
int al_two(int n);
int al_call(int n);
int al_args(int a, int b, int c, int d, int e, int f, int g, int h);
int al_loop(int n);
int al_rec(int n);
int al_cb(int n);
int al_va(int n, ...);
struct al_s al_sret(int n);
long long al_ll(int n, long long x);
int al_far(int n);
int ext(int x) { return x * 2654435 + 12345; }
int ext8(int a, int b, int c, int d, int e, int f, int g, int h) {
  return a + b * 3 + c * 5 + d * 7 + e * 11 + f * 13 + g * 17 + h * 19; }
static int *first;
int note(int *p) { if (!first) first = p; p[0] += 3; return 100000 * (first == p); }
/* Has a frame pointer of its own. */
int cb(int *p, int n) { int t[n + 2]; int i, s = 0;
  for (i = 0; i < n; i++) t[i] = p[i] ^ 0x55;
  t[n] = 1; t[n + 1] = 2;
  for (i = 0; i < n + 2; i++) s += t[i];
  return s; }
/* main keeps an array of its own, addressed from its frame pointer, across
   every call. */
int main(void) { volatile int vn = 9; int keep[vn]; int i, n; struct al_s s; long long x;
  for (i = 0; i < vn; i++) keep[i] = 1000 + i;
  report(1, al_vla(10));
  report(2, al_two(17));
  report(3, al_call(12));
  report(4, al_args(6, 2, 3, 4, 5, 6, 7, 8));
  report(5, al_loop(20));
  report(6, al_rec(30));
  report(7, al_cb(11));
  report(8, al_va(5, 3, 1, 4, 1, 5));
  s = al_sret(4);
  for (i = 0; i < 5; i++) report(9 + i, s.v[i]);
  x = al_ll(7, 0x123456789LL);
  report(14, (unsigned)x); report(15, (unsigned)(x >> 32));
  report(16, al_far(40));
  for (i = 0, n = 0; i < vn; i++) n += keep[i];
  report(17, n);
  return 0; }
