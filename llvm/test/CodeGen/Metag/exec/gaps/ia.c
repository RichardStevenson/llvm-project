//===-- ia.c - KNOWN FAILURE: inline assembly with a register constraint ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
int ia(int a) { int r; __asm__("ADD %0, %1, #5" : "=r"(r) : "r"(a)); return r; }
