//===-- sr.c - KNOWN FAILURE: a two-word struct returned by value ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
struct P { int a, b; };
struct P g(int x) { struct P p; p.a = x; p.b = x * 2; return p; }
