//===-- bf_main.c - driver for bf.c, built by the reference compiler ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
#include "harness.h"
struct F { unsigned a : 3; int b : 5; unsigned c : 12; signed char d; short e; };
int bf(struct F *f, char c);
int main(void) { struct F f = { 7, -14, 0xabc, -5, -300 }; report(1, bf(&f, (char)0xf0)); report(2, sizeof f);
  report(3, *(unsigned *)&f); return 0; }
