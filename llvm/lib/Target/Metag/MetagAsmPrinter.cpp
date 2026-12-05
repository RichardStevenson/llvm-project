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
#include "MetagInstrInfo.h"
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

  bool PrintAsmOperand(const MachineInstr *MI, unsigned OpNo,
                       const char *ExtraCode, raw_ostream &OS) override;
  bool PrintAsmMemoryOperand(const MachineInstr *MI, unsigned OpNo,
                             const char *ExtraCode, raw_ostream &OS) override;

  static char ID;
};
} // end anonymous namespace

void MetagAsmPrinter::emitInstruction(const MachineInstr *MI) {
  // Only a CFG edge to the resume block of __builtin_setjmp.
  if (MI->getOpcode() == Metag::SJLJ_SETUP)
    return;
  // A unit rule broken here would only show as an assembler error later
  // (or, for a form the assembler takes, as a wrong result): stop now.
  if (const char *Err = Metag::unitError(*MI))
    reportFatalUsageError(Twine("Metag: ") + Err + " in function " +
                             MF->getName());
  MetagMCInstLower MCInstLowering(OutContext, *this);
  MCInst TmpInst;
  MCInstLowering.lower(MI, TmpInst);
  EmitToStreamer(*OutStreamer, TmpInst);
}

// Operands of inline assembly, written the way the GNU assembler reads them:
// a register by name, a constant with '#', memory as [register].
bool MetagAsmPrinter::PrintAsmOperand(const MachineInstr *MI, unsigned OpNo,
                                      const char *ExtraCode, raw_ostream &OS) {
  if (ExtraCode && ExtraCode[0])
    return AsmPrinter::PrintAsmOperand(MI, OpNo, ExtraCode, OS);
  const MachineOperand &MO = MI->getOperand(OpNo);
  switch (MO.getType()) {
  case MachineOperand::MO_Register:
    OS << MetagInstPrinter::getRegisterName(MO.getReg());
    return false;
  case MachineOperand::MO_Immediate:
    OS << '#' << MO.getImm();
    return false;
  default:
    return true;
  }
}

bool MetagAsmPrinter::PrintAsmMemoryOperand(const MachineInstr *MI,
                                            unsigned OpNo,
                                            const char *ExtraCode,
                                            raw_ostream &OS) {
  const MachineOperand &MO = MI->getOperand(OpNo);
  if ((ExtraCode && ExtraCode[0]) || !MO.isReg())
    return true;
  OS << '[' << MetagInstPrinter::getRegisterName(MO.getReg()) << ']';
  return false;
}

char MetagAsmPrinter::ID = 0;

INITIALIZE_PASS(MetagAsmPrinter, "metag-asm-printer", "Metag Assembly Printer",
                false, false)

extern "C" LLVM_ABI LLVM_EXTERNAL_VISIBILITY void
LLVMInitializeMetagAsmPrinter() {
  RegisterAsmPrinter<MetagAsmPrinter> X(getTheMetagTarget());
}
