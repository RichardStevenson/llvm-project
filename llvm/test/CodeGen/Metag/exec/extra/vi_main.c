//===-- vi_main.c - driver for vi.c, built by the reference compiler ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
#include "harness.h"
long long vi(int n, ...);
static void rep(unsigned t, long long v) {
  report(t, (unsigned)v);
  report(t + 1, (unsigned)((unsigned long long)v >> 32));
}
int main(void) {
  int x = 0x1234567, y = -99;
  rep(1, vi(0));
  rep(3, vi(1, 5, 0x1122334455667788LL, 1.5, &x));
  rep(5, vi(2, 1, 0x1122334455667788LL, 1.5, &x, -7, -2LL, -0.25, &y));
  rep(7, vi(3, 1, 2LL, 3.0, &x, 4, 5LL, 6.0, &y, 7, 8LL, 9.0, &x));
  return 0;
}
