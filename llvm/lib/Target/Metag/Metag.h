//===-- Metag.h - Top-level interface for the Metag backend -*- C++ -*- ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIB_TARGET_METAG_METAG_H
#define LLVM_LIB_TARGET_METAG_METAG_H

#include "MCTargetDesc/MetagMCTargetDesc.h"
#include "llvm/Support/CodeGen.h"

namespace llvm {
class FunctionPass;
class MetagTargetMachine;
class PassRegistry;

FunctionPass *createMetagISelDag(MetagTargetMachine &TM,
                                 CodeGenOptLevel OptLevel);

FunctionPass *createMetagPeepholePass();
FunctionPass *createMetagSoftFloatOrderPass();

void initializeMetagAsmPrinterPass(PassRegistry &);
void initializeMetagDAGToDAGISelLegacyPass(PassRegistry &);

} // namespace llvm

#endif // LLVM_LIB_TARGET_METAG_METAG_H
