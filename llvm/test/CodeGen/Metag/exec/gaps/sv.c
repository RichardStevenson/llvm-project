//===-- sv.c - KNOWN FAILURE: a two-word struct passed by value ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
struct P { int a, b; };
int f(struct P p, int k) { return p.a * 3 + p.b + k; }
