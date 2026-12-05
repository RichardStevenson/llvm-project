//===-- MetagSoftFloatOrder.cpp - Operand order of soft-float additions ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// Floating-point addition is a call (___addsf3, ___adddf3).  Those routines
// exchange their operands first when the first one has the smaller exponent.
// In an accumulation, x = x + k, the running value is usually the larger,
// but InstCombine orders the operands as (k, x), with the phi second, so
// every turn pays for the exchange.  This pass puts the running value first
// again: an addition whose second operand is a phi fed by the addition
// itself, and whose first operand is not a phi, has its operands swapped.
//
//===----------------------------------------------------------------------===//

#include "Metag.h"
#include "llvm/ADT/STLExtras.h"
#include "llvm/IR/Function.h"
#include "llvm/IR/InstrTypes.h"
#include "llvm/IR/Instructions.h"
#include "llvm/Pass.h"
#include "llvm/Support/CommandLine.h"

using namespace llvm;

static cl::opt<bool> EnableOrder("metag-fadd-order", cl::Hidden,
                                 cl::init(true),
                                 cl::desc("Running value first in soft-float "
                                          "accumulations"));

namespace {
class MetagSoftFloatOrder : public FunctionPass {
public:
  static char ID;
  MetagSoftFloatOrder() : FunctionPass(ID) {}

  StringRef getPassName() const override {
    return "Metag soft-float addition operand order";
  }

  bool runOnFunction(Function &F) override {
    if (!EnableOrder || skipFunction(F))
      return false;
    bool Changed = false;
    for (BasicBlock &BB : F)
      for (Instruction &I : BB) {
        auto *BO = dyn_cast<BinaryOperator>(&I);
        if (!BO || BO->getOpcode() != Instruction::FAdd)
          continue;
        auto *Acc = dyn_cast<PHINode>(BO->getOperand(1));
        if (!Acc || isa<PHINode>(BO->getOperand(0)) ||
            !is_contained(Acc->incoming_values(), BO))
          continue;
        BO->swapOperands();
        Changed = true;
      }
    return Changed;
  }
};
} // end anonymous namespace

char MetagSoftFloatOrder::ID = 0;

FunctionPass *llvm::createMetagSoftFloatOrderPass() {
  return new MetagSoftFloatOrder();
}
