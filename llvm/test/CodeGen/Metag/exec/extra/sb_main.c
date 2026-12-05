//===-- sb_main.c - driver for sb.c, built by the reference compiler ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
#include "harness.h"
struct B { int v[5]; };
int h(struct B b, int k);
int main(void) { struct B b = { { 1, 2, 3, 4, 50 } }; report(1, h(b, 100)); return 0; }
