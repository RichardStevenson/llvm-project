//===-- s64_main.c - driver for s64.c, built by the reference compiler ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
#include "harness.h"
long long sh(long long a, int n); unsigned long long ush(unsigned long long a, int n);
int cmp64(long long a, long long b); long long sel64(int c, long long a, long long b);
int main(void) { unsigned long long r; int i, s = 0;
  for (i = 1; i < 62; i += 5) { r = sh(-0x123456789abLL, i); report(1, (unsigned)r); report(2, (unsigned)(r >> 32));
    r = ush(0x8123456789abcdefULL, i); report(3, (unsigned)r); report(4, (unsigned)(r >> 32)); }
  s = cmp64(-1, 1) + 8 * cmp64(1LL << 40, 1) + 64 * cmp64(5, 5) + 512 * cmp64(-(1LL << 40), -1); report(5, s);
  r = sel64(1, 1LL << 33, 7); report(6, (unsigned)r); report(7, (unsigned)(r >> 32));
  r = sel64(0, 1LL << 33, 0x100000001LL); report(8, (unsigned)r); report(9, (unsigned)(r >> 32)); return 0; }
