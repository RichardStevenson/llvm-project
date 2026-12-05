//===-- fp.c - extra execution test: software floating point through the runtime's routines ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
float fmix(float a, float b) { return a * b + a - b; }
double dmix(double a, double b, int k) { return a * b + a / b - k; }
int f2i(float a) { return (int)(a * 100.0f); }
float i2f(int a) { return (float)a / 8; }
