//===-- sw.c - extra execution test: a dense switch (lowered to compare and branch; there are no jump tables) ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
int sw(int x) { switch (x) { case 0: return 11; case 1: return 22; case 2: return 37; case 3: return 41;
  case 4: return 53; case 5: return 67; case 6: return 71; case 7: return 89; default: return -1; } }
