//===-- ns.c - small structs inside structs and arrays: every struct is word-aligned ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
#include "ns.h"
int ns_sum(const struct rgb *p, int n) {
  int i, s = 0;
  for (i = 0; i < n; i++)
    s = s * 3 + p[i].r + p[i].g * 5 + p[i].b * 7;
  return s;
}
struct px ns_mk(struct rgb c, int a) {
  struct px p;
  p.c = c;
  p.a = (unsigned char)a;
  return p;
}
int ns_get(int k, struct px p, int m) { return p.c.r + p.c.g * k + p.c.b * m + p.a * 1000; }
void ns_fill(struct tri *t, int v) {
  int i;
  for (i = 0; i < 3; i++) {
    t->v[i].r = (unsigned char)(v + i);
    t->v[i].g = (unsigned char)(v * 2 + i);
    t->v[i].b = (unsigned char)(v * 3 + i);
  }
  t->tag = (short)(v * 100);
}
struct tri ns_tri(struct tri t) { t.tag++; t.v[2].b ^= 0x55; return t; }
unsigned ns_size(int which) {
  switch (which) {
  case 0: return sizeof(struct rgb);
  case 1: return sizeof(struct px);
  case 2: return sizeof(struct tri);
  case 3: return __builtin_offsetof(struct px, a);
  case 4: return __builtin_offsetof(struct tri, tag);
  }
  return 0;
}
