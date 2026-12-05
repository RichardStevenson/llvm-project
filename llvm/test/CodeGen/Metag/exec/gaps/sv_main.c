//===-- sv_main.c - driver for sv.c, built by the reference compiler ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
#include "harness.h"
struct P { int a, b; };
int f(struct P p, int k);
int main(void) { struct P p = { 5, 7 }; report(1, f(p, 100)); return 0; }
