//===-- MetagFrameLowering.cpp - Metag frame lowering ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// The stack grows towards higher addresses.  On entry A0StP points at the
// first free word; arguments that did not fit in registers lie just below
// it.  A function raises A0StP once by its whole frame size and addresses
// everything below the new A0StP:
//
//        higher addresses
//      +----------------------+  <- A0StP in the function body
//      | outgoing arguments   |
//      | locals, spill slots  |
//      | callee-saved saves   |
//      +----------------------+  <- A0StP on entry
//      | incoming arguments   |
//        lower addresses
//
// Nothing is ever written at or above A0StP, so an interrupt that pushes
// its state there cannot damage the frame.
//
//===----------------------------------------------------------------------===//

#include "MetagFrameLowering.h"
#include "MCTargetDesc/MetagMCTargetDesc.h"
#include "MetagSubtarget.h"
#include "llvm/CodeGen/MachineFrameInfo.h"
#include "llvm/CodeGen/MachineFunction.h"
#include "llvm/CodeGen/MachineInstrBuilder.h"
#include "llvm/Support/ErrorHandling.h"

using namespace llvm;

MetagFrameLowering::MetagFrameLowering(const MetagSubtarget &STI)
    : TargetFrameLowering(TargetFrameLowering::StackGrowsUp, Align(8), 0,
                          Align(8)) {}

void MetagFrameLowering::emitPrologue(MachineFunction &MF,
                                      MachineBasicBlock &MBB) const {
  const MachineFrameInfo &MFI = MF.getFrameInfo();
  const TargetInstrInfo &TII = *MF.getSubtarget().getInstrInfo();
  uint64_t StackSize = MFI.getStackSize();
  if (StackSize == 0)
    return;
  if (StackSize > 65535)
    report_fatal_error("Metag: stack frame is larger than 64K");

  // Raise the stack pointer before the callee-saved registers are stored
  // below it.
  BuildMI(MBB, MBB.begin(), DebugLoc(), TII.get(Metag::ADDxi), Metag::A0StP)
      .addReg(Metag::A0StP)
      .addImm(StackSize)
      .setMIFlag(MachineInstr::FrameSetup);
}

void MetagFrameLowering::emitEpilogue(MachineFunction &MF,
                                      MachineBasicBlock &MBB) const {
  const MachineFrameInfo &MFI = MF.getFrameInfo();
  const TargetInstrInfo &TII = *MF.getSubtarget().getInstrInfo();
  uint64_t StackSize = MFI.getStackSize();
  if (StackSize == 0)
    return;

  // The callee-saved registers have been reloaded by now.
  MachineBasicBlock::iterator MBBI = MBB.getFirstTerminator();
  DebugLoc DL = MBBI != MBB.end() ? MBBI->getDebugLoc() : DebugLoc();
  BuildMI(MBB, MBBI, DL, TII.get(Metag::SUBxi), Metag::A0StP)
      .addReg(Metag::A0StP)
      .addImm(StackSize)
      .setMIFlag(MachineInstr::FrameDestroy);
}

// The outgoing-argument area is part of the frame, so the call-frame
// pseudos need no code.
MachineBasicBlock::iterator MetagFrameLowering::eliminateCallFramePseudoInstr(
    MachineFunction &MF, MachineBasicBlock &MBB,
    MachineBasicBlock::iterator I) const {
  return MBB.erase(I);
}
