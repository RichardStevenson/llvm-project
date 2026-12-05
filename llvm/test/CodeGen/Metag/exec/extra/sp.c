//===-- sp.c - extra execution test: values live across many calls (callee-saved registers and spills) ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
int ext(int);
int sp(int a, int b, int c, int d, int e, int f) {
  int g = ext(a) + b, h = ext(b) ^ c, i = ext(c) - d, j = ext(d) * e, k = ext(e) | f, l = ext(f) + a;
  int m = ext(g + h), n = ext(i + j), o = ext(k + l);
  return g + h * 3 + i * 5 + j * 7 + k * 11 + l * 13 + m * 17 + n * 19 + o * 23 + a + b + c + d + e + f; }
