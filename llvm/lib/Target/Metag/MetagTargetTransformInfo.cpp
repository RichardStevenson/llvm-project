//===-- MetagTargetTransformInfo.cpp - Metag specific TTI -----------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "MetagTargetTransformInfo.h"
#include "llvm/Analysis/LoopInfo.h"
#include "llvm/Analysis/ScalarEvolution.h"
#include "llvm/IR/Instructions.h"
#include "llvm/IR/IntrinsicInst.h"

using namespace llvm;

#define DEBUG_TYPE "metagtti"

// TXRPT is one register, and nothing saves it across a call.  A loop may
// count in it only if nothing in the loop can become a call: no calls or
// inline assembly, no division (a library call here), no floating point
// (soft float), no 64-bit multiply, no atomics, nothing wider than 64 bits.
static bool mayBecomeCall(const Instruction &I) {
  if (const auto *II = dyn_cast<IntrinsicInst>(&I)) {
    switch (II->getIntrinsicID()) {
    case Intrinsic::lifetime_start:
    case Intrinsic::lifetime_end:
    case Intrinsic::assume:
    case Intrinsic::experimental_noalias_scope_decl:
    case Intrinsic::dbg_declare:
    case Intrinsic::dbg_value:
    case Intrinsic::dbg_label:
    // Expanded into instructions here.
    case Intrinsic::smin:
    case Intrinsic::smax:
    case Intrinsic::umin:
    case Intrinsic::umax:
    case Intrinsic::abs:
    case Intrinsic::bswap:
    case Intrinsic::bitreverse:
    case Intrinsic::ctpop:
    case Intrinsic::ctlz:
    case Intrinsic::cttz:
    case Intrinsic::fshl:
    case Intrinsic::fshr:
    case Intrinsic::uadd_sat:
    case Intrinsic::usub_sat:
    case Intrinsic::sadd_sat:
    case Intrinsic::ssub_sat:
    case Intrinsic::uadd_with_overflow:
    case Intrinsic::usub_with_overflow:
    case Intrinsic::sadd_with_overflow:
    case Intrinsic::ssub_with_overflow:
    case Intrinsic::expect:
      break;
    default:
      return true;
    }
  } else if (isa<CallBase>(I))
    return true;
  if (I.isAtomic())
    return true;
  switch (I.getOpcode()) {
  case Instruction::UDiv:
  case Instruction::SDiv:
  case Instruction::URem:
  case Instruction::SRem:
    return true;
  case Instruction::Mul:
    if (I.getType()->getScalarSizeInBits() > 32)
      return true;
    break;
  default:
    break;
  }
  if (I.getType()->isFPOrFPVectorTy() || I.getType()->isVectorTy())
    return true;
  if (I.getType()->isIntegerTy() && I.getType()->getIntegerBitWidth() > 64)
    return true;
  for (const Value *Op : I.operands()) {
    Type *T = Op->getType();
    if (T->isFPOrFPVectorTy() || T->isVectorTy())
      return true;
    if (T->isIntegerTy() && T->getIntegerBitWidth() > 64)
      return true;
  }
  return false;
}

bool MetagTTIImpl::isHardwareLoopProfitable(Loop *L, ScalarEvolution &SE,
                                            AssumptionCache &AC,
                                            TargetLibraryInfo *LibInfo,
                                            HardwareLoopInfo &HWLoopInfo) const {
  // Setting the count takes one or two instructions more than the compare
  // it saves, so code built for the smallest size does not use it.
  if (L->getHeader()->getParent()->hasMinSize())
    return false;
  if (!SE.hasLoopInvariantBackedgeTakenCount(L))
    return false;
  for (BasicBlock *BB : L->blocks())
    for (Instruction &I : *BB) {
      if (mayBecomeCall(I))
        return false;
      // A loop that already holds a hardware loop.
      if (const auto *II = dyn_cast<IntrinsicInst>(&I))
        if (II->getIntrinsicID() == Intrinsic::set_loop_iterations ||
            II->getIntrinsicID() == Intrinsic::loop_decrement)
          return false;
    }

  LLVMContext &C = L->getHeader()->getContext();
  HWLoopInfo.CountType = Type::getInt32Ty(C);
  HWLoopInfo.LoopDecrement = ConstantInt::get(HWLoopInfo.CountType, 1);
  HWLoopInfo.IsNestingLegal = false;
  HWLoopInfo.CounterInReg = false;
  HWLoopInfo.PerformEntryTest = false;
  return true;
}

// Tells loop strength reduction that the exit compare of a loop that will
// count in TXRPT costs nothing.
bool MetagTTIImpl::canSaveCmp(Loop *L, CondBrInst **BI, ScalarEvolution *SE,
                              LoopInfo *LI, DominatorTree *DT,
                              AssumptionCache *AC,
                              TargetLibraryInfo *LibInfo) const {
  // The hardware loops pass converts inner loops first and then stops.
  for (Loop *Inner : *L)
    if (canSaveCmp(Inner, BI, SE, LI, DT, AC, LibInfo))
      return false;

  HardwareLoopInfo HWLoopInfo(L);
  if (!HWLoopInfo.canAnalyze(*LI))
    return false;
  if (!isHardwareLoopProfitable(L, *SE, *AC, LibInfo, HWLoopInfo))
    return false;
  if (!HWLoopInfo.isHardwareLoopCandidate(*SE, *LI, *DT))
    return false;
  *BI = HWLoopInfo.ExitBranch;
  return true;
}
