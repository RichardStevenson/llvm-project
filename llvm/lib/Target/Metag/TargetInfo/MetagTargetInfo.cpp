//===-- MetagTargetInfo.cpp - Metag target registration ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "TargetInfo/MetagTargetInfo.h"
#include "llvm/MC/TargetRegistry.h"
#include "llvm/Support/Compiler.h"

using namespace llvm;

Target &llvm::getTheMetagTarget() {
  static Target TheMetagTarget;
  return TheMetagTarget;
}

extern "C" LLVM_ABI LLVM_EXTERNAL_VISIBILITY void
LLVMInitializeMetagTargetInfo() {
  RegisterTarget<Triple::metag> X(getTheMetagTarget(), "metag",
                                  "Imagination META [experimental]", "Metag");
}
