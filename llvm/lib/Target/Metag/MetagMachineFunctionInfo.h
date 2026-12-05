//===-- MetagMachineFunctionInfo.h - Metag per-function state -*- C++ -*- ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIB_TARGET_METAG_METAGMACHINEFUNCTIONINFO_H
#define LLVM_LIB_TARGET_METAG_METAGMACHINEFUNCTIONINFO_H

#include "llvm/CodeGen/MachineFunction.h"

namespace llvm {

class MetagMachineFunctionInfo : public MachineFunctionInfo {
  virtual void anchor();

  /// Virtual register holding the hidden struct-return pointer, which a
  /// function hands back in D0Re0.
  Register SRetReturnReg;

  /// In a variadic function: the fixed object at the first unnamed argument
  /// slot.  va_start points one word above it.
  int VarArgsFrameIndex = 0;

  /// In a function with a frame pointer: the slot the caller's A0FrP is
  /// kept in.
  int FramePointerSaveIndex = 0;

  /// The callee-saved register pairs (D0.n with D1.n, bit n) that the
  /// prologue pushes; zero if the registers are saved one by one.
  unsigned SavedPairs = 0;

  /// The function calls __builtin_setjmp, so it keeps a frame pointer.
  bool CallsSjLjSetjmp = false;

public:
  MetagMachineFunctionInfo() = default;
  MetagMachineFunctionInfo(const Function &F, const TargetSubtargetInfo *STI) {
  }

  MachineFunctionInfo *
  clone(BumpPtrAllocator &Allocator, MachineFunction &DestMF,
        const DenseMap<MachineBasicBlock *, MachineBasicBlock *> &Src2DstMBB)
      const override;

  Register getSRetReturnReg() const { return SRetReturnReg; }
  void setSRetReturnReg(Register Reg) { SRetReturnReg = Reg; }

  int getVarArgsFrameIndex() const { return VarArgsFrameIndex; }
  void setVarArgsFrameIndex(int FI) { VarArgsFrameIndex = FI; }

  int getFramePointerSaveIndex() const { return FramePointerSaveIndex; }
  void setFramePointerSaveIndex(int FI) { FramePointerSaveIndex = FI; }

  unsigned getSavedPairs() const { return SavedPairs; }
  void setSavedPairs(unsigned Pairs) { SavedPairs = Pairs; }

  bool callsSjLjSetjmp() const { return CallsSjLjSetjmp; }
  void setCallsSjLjSetjmp(bool V) { CallsSjLjSetjmp = V; }
};

} // namespace llvm

#endif // LLVM_LIB_TARGET_METAG_METAGMACHINEFUNCTIONINFO_H
