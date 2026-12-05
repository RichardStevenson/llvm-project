//===-- ly_main.c - driver for ly.c, built by the reference compiler ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
#include "harness.h"
unsigned ly_count(void);
unsigned ly(unsigned i);
int main(void) {
  unsigned i, n = ly_count() + 5;
  report(1, n);
  for (i = 0; i < n; i++)
    report(0x100 + i, ly(i));
  return 0;
}
