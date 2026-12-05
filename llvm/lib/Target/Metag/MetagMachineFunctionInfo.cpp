//===-- MetagMachineFunctionInfo.cpp - Metag per-function state ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "MetagMachineFunctionInfo.h"

using namespace llvm;

void MetagMachineFunctionInfo::anchor() {}

MachineFunctionInfo *MetagMachineFunctionInfo::clone(
    BumpPtrAllocator &Allocator, MachineFunction &DestMF,
    const DenseMap<MachineBasicBlock *, MachineBasicBlock *> &Src2DstMBB)
    const {
  return DestMF.cloneInfo<MetagMachineFunctionInfo>(*this);
}
