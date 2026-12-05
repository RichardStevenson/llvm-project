//===-- sp_main.c - driver for sp.c, built by the reference compiler ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
#include "harness.h"
int sp(int a, int b, int c, int d, int e, int f);
int ext(int x) { return x * 2654435 + 12345; }
int main(void) { report(1, sp(1, 2, 3, 4, 5, 6)); return 0; }
