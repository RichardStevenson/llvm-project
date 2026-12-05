//===-- sb.c - KNOWN FAILURE: a five-word struct passed by value ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
struct B { int v[5]; };
int h(struct B b, int k) { return b.v[0] + b.v[4] + k; }
