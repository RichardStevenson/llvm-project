//===-- MetagInstPrinter.cpp - Metag instruction printer ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "MetagInstPrinter.h"
#include "MetagMCTargetDesc.h"
#include "llvm/MC/MCAsmInfo.h"
#include "llvm/MC/MCExpr.h"
#include "llvm/MC/MCInst.h"
#include "llvm/MC/MCInstrInfo.h"
#include "llvm/Support/ErrorHandling.h"

using namespace llvm;

#define DEBUG_TYPE "asm-printer"

#include "MetagGenAsmWriter.inc"

void MetagInstPrinter::printRegName(raw_ostream &O, MCRegister Reg) {
  O << getRegisterName(Reg);
}

void MetagInstPrinter::printInst(const MCInst *MI, uint64_t Address,
                                 StringRef Annot, const MCSubtargetInfo &STI,
                                 raw_ostream &O) {
  printInstruction(MI, Address, O);
  printAnnotation(O, Annot);
}

void MetagInstPrinter::printOperand(const MCInst *MI, unsigned OpNo,
                                    raw_ostream &O) {
  const MCOperand &Op = MI->getOperand(OpNo);
  if (Op.isReg()) {
    O << getRegisterName(Op.getReg());
  } else if (Op.isImm()) {
    O << Op.getImm();
  } else {
    assert(Op.isExpr() && "unknown operand kind in printOperand");
    MAI.printExpr(O, *Op.getExpr());
  }
}

// [base] or [base+#offset]
void MetagInstPrinter::printMemOperand(const MCInst *MI, unsigned OpNo,
                                       raw_ostream &O) {
  const MCOperand &Base = MI->getOperand(OpNo);
  const MCOperand &Off = MI->getOperand(OpNo + 1);
  O << '[' << getRegisterName(Base.getReg());
  if (Off.getImm() != 0)
    O << "+#" << Off.getImm();
  O << ']';
}

void MetagInstPrinter::printCCOperand(const MCInst *MI, unsigned OpNo,
                                      raw_ostream &O) {
  switch (MI->getOperand(OpNo).getImm()) {
  default:
    llvm_unreachable("unknown condition code");
  case MetagCC::EQ:
    O << "EQ";
    break;
  case MetagCC::NE:
    O << "NE";
    break;
  case MetagCC::LT:
    O << "LT";
    break;
  case MetagCC::GE:
    O << "GE";
    break;
  case MetagCC::GT:
    O << "GT";
    break;
  case MetagCC::LE:
    O << "LE";
    break;
  case MetagCC::LO:
    O << "LO";
    break;
  case MetagCC::HS:
    O << "HS";
    break;
  case MetagCC::HI:
    O << "HI";
    break;
  case MetagCC::LS:
    O << "LS";
    break;
  }
}
