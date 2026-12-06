//===-- vt_main.c - driver for vt.c, built by the reference compiler ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
#include "harness.h"
unsigned trellis(const signed char *in, unsigned n, unsigned *out, int *last);
unsigned truths(const int *a, const int *b, unsigned n);
struct far { int head[40]; short mid[600]; unsigned char tail[900]; int end; };
int reach(struct far *f, int v);
int sad(const int *a, const int *b, unsigned n);
int mag(int x);
static unsigned x = 0x9e3779b9u;
static unsigned rnd(void) { x = x * 1664525u + 1013904223u; return x >> 8; }
static signed char in[3 * 100];
static unsigned dec[200];
static int last[64], a[64], b[64];
static struct far f;
int main(void) {
  unsigned i, h;
  for (i = 0; i < 300; i++) in[i] = (signed char)((int)(rnd() % 255u) - 127);
  h = trellis(in, 100, dec, last);
  for (i = 0; i < 200; i++) h = h * 31 + dec[i];
  report(1, h);
  for (h = 0, i = 0; i < 64; i++) h = h * 33 + (unsigned)last[i];
  report(2, h);
  for (i = 0; i < 64; i++) { a[i] = (int)(rnd() % 2001u) - 1000 + (i == 5) * 1500; b[i] = (int)(rnd() % 2001u) - 1000; }
  b[7] = a[7];
  report(3, truths(a, b, 64));
  report(4, truths(b, a, 33));
  for (i = 0; i < 40; i++) f.head[i] = (int)rnd();
  for (i = 0; i < 600; i++) f.mid[i] = (short)rnd();
  for (i = 0; i < 900; i++) f.tail[i] = (unsigned char)rnd();
  report(5, (unsigned)reach(&f, 12345));
  report(6, (unsigned)f.head[33] ^ (unsigned)f.mid[500] ^ f.tail[880] ^ (unsigned)f.end);
  report(7, (unsigned)sad(a, b, 64));
  report(8, (unsigned)mag(-2147483647) + (unsigned)mag(-7) + (unsigned)mag(9) + (unsigned)mag(0));
  return 0;
}
