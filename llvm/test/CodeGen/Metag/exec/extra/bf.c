//===-- bf.c - extra execution test: bit-fields, signed char and short members, plain char arguments ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
struct F { unsigned a : 3; int b : 5; unsigned c : 12; signed char d; short e; };
int bf(struct F *f, char c) { f->a += 1; f->b -= 3; f->c ^= 0x555; return f->a + f->b * 16 + f->c * 256 + f->d + f->e + (c >> 1); }
