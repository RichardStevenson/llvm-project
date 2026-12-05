//===-- bv_main.c - driver for bv.c, built by the reference compiler ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
#include "harness.h"
struct bv_k { int w[1025]; };
struct bv_m { int w[2000]; };
struct bv_c { char c[4103]; };
struct bv_b { int w[0x4000]; };
int bv_m_sum(struct bv_m s);
int bv_k_mid(int a, struct bv_k s, int b);
int bv_c_take(int a, struct bv_c s);
int bv_b_at(struct bv_b s, int x);
int bv_call_k(struct bv_k *p);
int bv_call_m(struct bv_m *p);
int bv_call_c(struct bv_c *p);
int bv_call_b(struct bv_b *p, int x);
int bv_vla(int n, struct bv_k *p);
int bv_call_two(struct bv_k *p, struct bv_k *q);
int bv_va(int n, ...);
int ext_k(int a, struct bv_k s, int b) {
  return a * 3 + s.w[0] + s.w[1019] * 5 + s.w[1020] * 7 + s.w[1024] * 11 + b * 13; }
int ext_m(struct bv_m s) { int i, t = 0; for (i = 0; i < 2000; i += 3) t += s.w[i] ^ i; return t; }
int ext_c(int a, struct bv_c s) { return a + s.c[1] * 3 + s.c[4099] * 5 + s.c[4102] * 7; }
int ext_b(struct bv_b s, int x) { return s.w[x] * 3 + s.w[0x3ffa] + s.w[0x3fff] * 5; }
static struct bv_k k, k2;
static struct bv_m m;
static struct bv_c c;
static struct bv_b b;
int main(void) { int i;
  for (i = 0; i < 1025; i++) { k.w[i] = i * 31 + 7; k2.w[i] = i * 17 - 5; }
  for (i = 0; i < 2000; i++) m.w[i] = i * i - 3 * i;
  for (i = 0; i < 4103; i++) c.c[i] = (char)(i * 13 + 1);
  for (i = 0; i < 0x4000; i++) b.w[i] = i * 3 + 1;
  report(1, bv_m_sum(m));
  report(2, bv_k_mid(5, k, 6));
  report(3, k.w[3]);
  report(4, bv_c_take(2, c));
  report(5, bv_b_at(b, 12345));
  report(6, bv_call_k(&k));
  report(7, bv_call_m(&m));
  report(8, bv_call_c(&c));
  report(9, bv_call_b(&b, 777));
  report(10, bv_vla(13, &k));
  report(11, bv_call_two(&k, &k2));
  report(12, bv_va(4, k, 99));
  return 0; }
