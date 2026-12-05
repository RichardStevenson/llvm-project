//===-- cg.c - extra execution test: computed goto (indirect branch through a table of block addresses) ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
int cg(int x) { static void *t[] = { &&a, &&b, &&c }; goto *t[x % 3]; a: return 10; b: return 20; c: return 30; }
