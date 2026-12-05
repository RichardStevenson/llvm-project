//===-- cg_main.c - driver for cg.c, built by the reference compiler ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
#include "harness.h"
int cg(int x);
int main(void) { report(1, cg(0) + cg(4) * 2 + cg(8) * 5); return 0; }
