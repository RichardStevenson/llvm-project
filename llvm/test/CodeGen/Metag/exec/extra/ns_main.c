//===-- ns_main.c - driver for ns.c, built by the reference compiler ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
#include "harness.h"
#include "ns.h"
static struct rgb pal[5] = {{1, 2, 3}, {40, 50, 60}, {7, 8, 9}, {100, 110, 120}, {250, 251, 252}};
int main(void) {
  struct px p;
  struct tri t, u;
  int i;
  for (i = 0; i < 5; i++)
    report(1 + i, ns_size(i));
  report(10, ns_sum(pal, 5));
  p = ns_mk(pal[3], 77);
  report(11, p.c.r | p.c.g << 8 | p.c.b << 16 | (unsigned)p.a << 24);
  report(12, ns_get(3, p, 11));
  ns_fill(&t, 9);
  report(13, t.v[0].r + t.v[1].g * 256 + t.v[2].b * 65536);
  report(14, t.tag);
  u = ns_tri(t);
  report(15, u.v[2].b + u.v[1].r * 256);
  report(16, u.tag);
  return 0;
}
