//===-- Metag.td - Describe the Metag target machine -*- tablegen -*- ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// Top-level description of the Imagination META (Metag) target.  This is a
// minimal backend: integer code only, assembly text output only.
//
//===----------------------------------------------------------------------===//

include "llvm/Target/Target.td"

include "MetagRegisterInfo.td"
include "MetagCallingConv.td"
include "MetagInstrInfo.td"

defm : RemapAllTargetPseudoPointerOperands<GPR>;

def : ProcessorModel<"generic", NoSchedModel, []>;

def MetagInstrInfo : InstrInfo;

def MetagInstPrinter : AsmWriter {
  string AsmWriterClassName = "InstPrinter";
  bit isMCAsmWriter = 1;
}

def Metag : Target {
  let InstructionSet = MetagInstrInfo;
  let AssemblyWriters = [MetagInstPrinter];
}
