//===-- vc.c - extra execution test: calling a variadic function built by the reference compiler ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
int sum(int n, ...);
int callsum(int a) { return sum(8, a, 2, 3, 4, 5, 6, 7, 8); }
