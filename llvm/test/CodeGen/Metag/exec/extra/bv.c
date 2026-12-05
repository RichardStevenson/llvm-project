//===-- bv.c - extra execution test: aggregates of more than 4096 bytes by value ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
/* The types, as in bv_main.c. */
struct bv_k { int w[1025]; };      /* 4100 bytes: just over the old limit */
struct bv_m { int w[2000]; };      /* six words in registers, 1994 on the stack */
struct bv_c { char c[4103]; };     /* not a multiple of four, alignment 1 */
struct bv_b { int w[0x4000]; };    /* 64K, as in pr20621-1 */
int ext_k(int a, struct bv_k s, int b);
int ext_m(struct bv_m s);
int ext_c(int a, struct bv_c s);
int ext_b(struct bv_b s, int x);

/* Callee: the whole aggregate from slot 0, words in registers and on the stack. */
int bv_m_sum(struct bv_m s) { int i, t = 0; for (i = 0; i < 2000; i++) t += s.w[i] * (i + 1); return t; }

/* Callee: after one word, so its slots start at 1; a word after it on the stack.
   The callee changes its copy only. */
int bv_k_mid(int a, struct bv_k s, int b) { s.w[3] += a; return s.w[0] + s.w[3] + s.w[1020] + s.w[1024] * 3 + b * 5; }

/* Callee: odd size. */
int bv_c_take(int a, struct bv_c s) { return a + s.c[0] + s.c[4096] * 3 + s.c[4102] * 5; }

/* Callee: 64K, indexed. */
int bv_b_at(struct bv_b s, int x) { return s.w[x] + s.w[0x3fff] + s.w[0]; }

/* Callers: functions built by the reference compiler receive what we pass. */
int bv_call_k(struct bv_k *p) { return ext_k(17, *p, 23); }
int bv_call_m(struct bv_m *p) { return ext_m(*p); }
int bv_call_c(struct bv_c *p) { return ext_c(9, *p); }
int bv_call_b(struct bv_b *p, int x) { return ext_b(*p, x); }

/* A caller with a variable-length array: the call raises the stack pointer itself. */
int bv_vla(int n, struct bv_k *p) { int a[n]; int i, s = 0;
  for (i = 0; i < n; i++) a[i] = i * 7;
  s = ext_k(a[n - 1], *p, a[0] + 1);
  for (i = 0; i < n; i++) s += a[i];
  return s; }

/* Two of them in one call; a copy changed by the callee does not reach the caller. */
int bv_two(struct bv_k a, struct bv_k b) { return a.w[0] - b.w[0] + a.w[1024] * 2 - b.w[1024] * 3; }
int bv_call_two(struct bv_k *p, struct bv_k *q) { int r = bv_two(*p, *q); r += bv_k_mid(1, *p, 2); return r + p->w[3]; }

/* va_arg of one, then a word after it. */
int bv_va(int n, ...) { __builtin_va_list ap; struct bv_k s; int t;
  __builtin_va_start(ap, n); s = __builtin_va_arg(ap, struct bv_k); t = __builtin_va_arg(ap, int);
  __builtin_va_end(ap);
  return n + s.w[0] + s.w[1024] * 3 + t * 5; }
