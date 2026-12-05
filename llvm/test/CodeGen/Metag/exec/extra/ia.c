//===-- ia.c - inline assembly with operands ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
// A register operand ("r"), a constant ("i"), memory ("m"), operands that are
// read and written ("+r"), and an empty statement used as a barrier.
int ia_reg(int a) { int r; __asm__("ADD %0, %1, #5" : "=r"(r) : "r"(a)); return r; }
int ia_imm(int a) { int r; __asm__("ADD %0, %1, %2" : "=r"(r) : "r"(a), "i"(21)); return r; }
int ia_mem(int *p) { int r; __asm__("GETD %0, %1" : "=r"(r) : "m"(*p)); return r; }
int ia_local(int a) {
  int v = a * 3, r;
  __asm__("GETD %0, %1" : "=r"(r) : "m"(v));
  return r;
}
int ia_inout(int a) { __asm__("ADD %0, %0, #7" : "+r"(a)); return a; }
int ia_three(int a, int b) {
  int r;
  __asm__("SUB %0, %1, %2" : "=r"(r) : "r"(a), "r"(b));
  return r;
}
int ia_barrier(const int *p, int n) {
  int s = 0, t = 0, i;
  for (i = 0; i < n; i++) {
    s += p[i];
    t += p[i] * i;
    __asm__("" : "+r"(s), "+r"(t));
  }
  return s ^ t;
}
void ia_store(int *p, int v) { __asm__ volatile("SETD [%0], %1" : : "r"(p), "r"(v) : "memory"); }
