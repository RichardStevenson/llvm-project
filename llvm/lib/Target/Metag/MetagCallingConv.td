//===-- MetagCallingConv.td - Metag callee-saved registers -*- tablegen -*- ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// Argument and result assignment is written in C++ (MetagISelLowering.cpp)
// because 64-bit arguments take a pair of slots in reverse order.  Only the
// callee-saved set is described here.
//
//===----------------------------------------------------------------------===//

def CSR_Metag : CalleeSavedRegs<(add D0_5, D0_6, D0_7, D1_5, D1_6, D1_7,
                                     D1RtP)>;

// Nothing is preserved: the resume point of __builtin_setjmp.
def CSR_NoRegs : CalleeSavedRegs<(add)>;
