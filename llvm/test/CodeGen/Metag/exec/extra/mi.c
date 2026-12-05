//===-- mi.c - extra execution test: bit counting, rotates, byte swap, clamps, division by constants, a 160-byte struct copy ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
unsigned pop(unsigned x) { unsigned n = 0; while (x) { x &= x - 1; n++; } return n; }
unsigned clz(unsigned x) { unsigned n = 0; if (!x) return 32; while (!(x & 0x80000000u)) { x <<= 1; n++; } return n; }
unsigned ctz(unsigned x) { unsigned n = 0; if (!x) return 32; while (!(x & 1)) { x >>= 1; n++; } return n; }
unsigned rot(unsigned x, unsigned n) { return (x << (n & 31)) | (x >> ((32 - n) & 31)); }
unsigned bsw(unsigned x) { return (x >> 24) | ((x >> 8) & 0xff00) | ((x << 8) & 0xff0000) | (x << 24); }
int iabs(int x) { return x < 0 ? -x : x; }
int clamp(int x, int lo, int hi) { return x < lo ? lo : x > hi ? hi : x; }
unsigned sat(unsigned a, unsigned b) { unsigned s = a + b; return s < a ? 0xffffffffu : s; }
unsigned div10(unsigned x) { return x / 10 + x % 10; }
int sdiv7(int x) { return x / 7 - x % 7; }
struct S { int a[40]; };
void cp(struct S *d, const struct S *s) { *d = *s; d->a[3] = 0; }
