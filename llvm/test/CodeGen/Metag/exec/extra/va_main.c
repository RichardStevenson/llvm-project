//===-- va_main.c - driver for va.c, built by the reference compiler ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
#include "harness.h"
int sum(int n, ...);
int main(void) { report(1, sum(3, 10, 20, 30)); return 0; }
