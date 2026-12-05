//===-- MetagMCTargetDesc.cpp - Metag target descriptions ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "MetagMCTargetDesc.h"
#include "MetagInstPrinter.h"
#include "MetagMCAsmInfo.h"
#include "TargetInfo/MetagTargetInfo.h"
#include "llvm/MC/MCInstrInfo.h"
#include "llvm/MC/MCRegisterInfo.h"
#include "llvm/MC/MCSubtargetInfo.h"
#include "llvm/MC/TargetRegistry.h"
#include "llvm/Support/Compiler.h"

using namespace llvm;

#define GET_INSTRINFO_MC_DESC
#include "MetagGenInstrInfo.inc"

#define GET_SUBTARGETINFO_MC_DESC
#include "MetagGenSubtargetInfo.inc"

#define GET_REGINFO_MC_DESC
#include "MetagGenRegisterInfo.inc"

static MCInstrInfo *createMetagMCInstrInfo() {
  MCInstrInfo *X = new MCInstrInfo();
  InitMetagMCInstrInfo(X);
  return X;
}

static MCRegisterInfo *createMetagMCRegisterInfo(const Triple &TT) {
  MCRegisterInfo *X = new MCRegisterInfo();
  InitMetagMCRegisterInfo(X, Metag::D1RtP);
  return X;
}

static MCAsmInfo *createMetagMCAsmInfo(const MCRegisterInfo &MRI,
                                       const Triple &TT,
                                       const MCTargetOptions &Options) {
  return new MetagMCAsmInfo(TT, Options);
}

static MCSubtargetInfo *createMetagMCSubtargetInfo(const Triple &TT,
                                                   StringRef CPU,
                                                   StringRef FS) {
  if (CPU.empty())
    CPU = "generic";
  return createMetagMCSubtargetInfoImpl(TT, CPU, /*TuneCPU*/ CPU, FS);
}

static MCInstPrinter *createMetagMCInstPrinter(const Triple &T,
                                               unsigned SyntaxVariant,
                                               const MCAsmInfo &MAI,
                                               const MCInstrInfo &MII,
                                               const MCRegisterInfo &MRI) {
  if (SyntaxVariant == 0)
    return new MetagInstPrinter(MAI, MII, MRI);
  return nullptr;
}

// There is no code emitter or assembler backend: this target writes assembly
// text for the GNU assembler and cannot write object files.
extern "C" LLVM_ABI LLVM_EXTERNAL_VISIBILITY void
LLVMInitializeMetagTargetMC() {
  Target &T = getTheMetagTarget();
  TargetRegistry::RegisterMCAsmInfo(T, createMetagMCAsmInfo);
  TargetRegistry::RegisterMCInstrInfo(T, createMetagMCInstrInfo);
  TargetRegistry::RegisterMCRegInfo(T, createMetagMCRegisterInfo);
  TargetRegistry::RegisterMCSubtargetInfo(T, createMetagMCSubtargetInfo);
  TargetRegistry::RegisterMCInstPrinter(T, createMetagMCInstPrinter);
}
