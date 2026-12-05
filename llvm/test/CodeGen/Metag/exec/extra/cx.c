//===-- cx.c - complex values and an empty struct, passed and returned ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
struct E0 { };
_Complex float cf(_Complex float a, int k) { return a * k + __extension__ 1.0fi; }
_Complex double cd(int k, _Complex double a) { return a + k; }
_Complex int cn(_Complex int a, _Complex int b) { return a + b * 3; }
_Complex short cs(int k, _Complex short a) { return a + (short)k; }
struct E0 e0(int a, struct E0 e, int b, int *out) { *out = a * 16 + b; return e; }
