//===-- sr_main.c - driver for sr.c, built by the reference compiler ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
#include "harness.h"
struct P { int a, b; };
struct P g(int x);
int main(void) { struct P p = g(21); report(1, p.a); report(2, p.b); return 0; }
