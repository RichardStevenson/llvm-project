//===-- sw_main.c - driver for sw.c, built by the reference compiler ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
#include "harness.h"
int sw(int x);
int main(void) { int i, s = 0; for (i = -2; i < 12; i++) s = s * 7 + sw(i); report(1, s); return 0; }
