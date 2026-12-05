//===-- MetagTargetTransformInfo.h - Metag specific TTI ---------*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// The generic cost model (BasicTTIImpl), plus the hardware loop: which loops
// may count their turns in TXRPT.
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIB_TARGET_METAG_METAGTARGETTRANSFORMINFO_H
#define LLVM_LIB_TARGET_METAG_METAGTARGETTRANSFORMINFO_H

#include "MetagSubtarget.h"
#include "MetagTargetMachine.h"
#include "llvm/Analysis/TargetTransformInfo.h"
#include "llvm/CodeGen/BasicTTIImpl.h"

namespace llvm {

class MetagTTIImpl final : public BasicTTIImplBase<MetagTTIImpl> {
  using BaseT = BasicTTIImplBase<MetagTTIImpl>;
  friend BaseT;

  const MetagSubtarget *ST;
  const MetagTargetLowering *TLI;

  const MetagSubtarget *getST() const { return ST; }
  const MetagTargetLowering *getTLI() const { return TLI; }

public:
  explicit MetagTTIImpl(const MetagTargetMachine *TM, const Function &F)
      : BaseT(TM, F.getDataLayout()), ST(TM->getSubtargetImpl(F)),
        TLI(ST->getTargetLowering()) {}

  bool isHardwareLoopProfitable(Loop *L, ScalarEvolution &SE,
                                AssumptionCache &AC,
                                TargetLibraryInfo *LibInfo,
                                HardwareLoopInfo &HWLoopInfo) const override;

  // Loop strength reduction should leave pointers that post-increment.
  TargetTransformInfo::AddressingModeKind
  getPreferredAddressingMode(const Loop *L,
                             ScalarEvolution *SE) const override {
    return TargetTransformInfo::AMK_PostIndexed;
  }

  bool canSaveCmp(Loop *L, CondBrInst **BI, ScalarEvolution *SE, LoopInfo *LI,
                  DominatorTree *DT, AssumptionCache *AC,
                  TargetLibraryInfo *LibInfo) const override;
};

} // namespace llvm

#endif // LLVM_LIB_TARGET_METAG_METAGTARGETTRANSFORMINFO_H
