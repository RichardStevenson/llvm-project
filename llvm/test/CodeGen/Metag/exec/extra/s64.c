//===-- s64.c - extra execution test: 64-bit shifts by a variable, compares and selects ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
long long sh(long long a, int n) { return (a << n) ^ (a >> (n + 1)); }
unsigned long long ush(unsigned long long a, int n) { return (a >> n) | (a << (64 - n)); }
int cmp64(long long a, long long b) { return (a < b) + 2 * ((unsigned long long)a < (unsigned long long)b) + 4 * (a == b); }
long long sel64(int c, long long a, long long b) { return c ? a - b : b * 3; }
