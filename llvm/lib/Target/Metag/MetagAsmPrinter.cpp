//===-- MetagAsmPrinter.cpp - Metag assembly writer ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// Prints machine code as assembly text for the GNU assembler.
//
//===----------------------------------------------------------------------===//

#include "MCTargetDesc/MetagInstPrinter.h"
#include "Metag.h"
#include "MetagMCInstLower.h"
#include "MetagTargetMachine.h"
#include "TargetInfo/MetagTargetInfo.h"
#include "llvm/CodeGen/AsmPrinter.h"
#include "llvm/CodeGen/MachineInstr.h"
#include "llvm/MC/MCAsmInfo.h"
#include "llvm/MC/MCInst.h"
#include "llvm/MC/MCStreamer.h"
#include "llvm/MC/TargetRegistry.h"
#include "llvm/Support/Compiler.h"

using namespace llvm;

#define DEBUG_TYPE "asm-printer"

namespace {
class MetagAsmPrinter : public AsmPrinter {
public:
  MetagAsmPrinter(TargetMachine &TM, std::unique_ptr<MCStreamer> Streamer)
      : AsmPrinter(TM, std::move(Streamer), ID) {}

  StringRef getPassName() const override { return "Metag Assembly Printer"; }

  void emitInstruction(const MachineInstr *MI) override;

  static char ID;
};
} // end anonymous namespace

void MetagAsmPrinter::emitInstruction(const MachineInstr *MI) {
  MetagMCInstLower MCInstLowering(OutContext, *this);
  MCInst TmpInst;
  MCInstLowering.lower(MI, TmpInst);
  EmitToStreamer(*OutStreamer, TmpInst);
}

char MetagAsmPrinter::ID = 0;

INITIALIZE_PASS(MetagAsmPrinter, "metag-asm-printer", "Metag Assembly Printer",
                false, false)

extern "C" LLVM_ABI LLVM_EXTERNAL_VISIBILITY void
LLVMInitializeMetagAsmPrinter() {
  RegisterAsmPrinter<MetagAsmPrinter> X(getTheMetagTarget());
}
