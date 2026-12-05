//===-- MetagMCAsmInfo.cpp - Metag assembly properties ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "MetagMCAsmInfo.h"

using namespace llvm;

void MetagMCAsmInfo::anchor() {}

MetagMCAsmInfo::MetagMCAsmInfo(const Triple &TT,
                               const MCTargetOptions &Options)
    : MCAsmInfoELF(Options) {
  CodePointerSize = 4;
  CalleeSaveStackSlotSize = 4;
  // The GNU assembler for this core starts a comment with '!'.
  CommentString = "!";
  // There is no assembly parser: inline assembly goes to the output as text.
  UseIntegratedAssembler = false;
  AlignmentIsInBytes = false;
  UsesELFSectionDirectiveForBSS = true;
  SupportsDebugInformation = false;
  StackGrowsUp = true;
}
