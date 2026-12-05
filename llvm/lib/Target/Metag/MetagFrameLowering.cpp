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
// A function that allocates stack space of a size known only at run time
// (alloca, a variable-length array) keeps the entry value of A0StP in the
// frame pointer A0FrP and addresses its frame from there; the caller's
// A0FrP is kept in a slot of the frame.  Such a function reserves no area
// for outgoing arguments: each call raises A0StP by what it needs, so the
// arguments are always the topmost words, and a dynamic allocation is
// simply the space from the old A0StP to the new one.
//
//      +----------------------+  <- A0StP in the function body
//      | (arguments of a call)|
//      | dynamic allocations  |
//      +----------------------+  <- A0FrP + frame size
//      | locals, spill slots  |
//      | callee-saved saves   |
//      +----------------------+  <- A0FrP = A0StP on entry
//      | incoming arguments   |
//
//===----------------------------------------------------------------------===//

#include "MetagFrameLowering.h"
#include "MCTargetDesc/MetagMCTargetDesc.h"
#include "MetagMachineFunctionInfo.h"
#include "MetagSubtarget.h"
#include "llvm/CodeGen/MachineFrameInfo.h"
#include "llvm/CodeGen/MachineFunction.h"
#include "llvm/CodeGen/MachineInstrBuilder.h"
#include "llvm/Support/ErrorHandling.h"

using namespace llvm;

MetagFrameLowering::MetagFrameLowering(const MetagSubtarget &STI)
    : TargetFrameLowering(TargetFrameLowering::StackGrowsUp, Align(8), 0,
                          Align(8)) {}

bool MetagFrameLowering::hasFPImpl(const MachineFunction &MF) const {
  return MF.getFrameInfo().hasVarSizedObjects();
}

void MetagFrameLowering::processFunctionBeforeFrameFinalized(
    MachineFunction &MF, RegScavenger *RS) const {
  if (!hasFP(MF))
    return;
  MF.getInfo<MetagMachineFunctionInfo>()->setFramePointerSaveIndex(
      MF.getFrameInfo().CreateStackObject(4, Align(4), false));
}

// Stores (opcode SETD) or loads (GETD) A0FrP in its slot.  A0StP is at the
// top of the fixed frame here, and so Below bytes above the slot.
static void accessFramePointerSlot(MachineBasicBlock &MBB,
                                   MachineBasicBlock::iterator I,
                                   const DebugLoc &DL,
                                   const TargetInstrInfo &TII, unsigned Opc,
                                   int64_t Below, MachineInstr::MIFlag Flag) {
  Register Base = Metag::A0StP;
  int64_t Offset = -Below;
  if (Below > 8192) {
    // Beyond the reach of the instruction: use the scratch register.
    BuildMI(MBB, I, DL, TII.get(Metag::MOVrr), Metag::A0_2)
        .addReg(Metag::A0StP)
        .setMIFlag(Flag);
    BuildMI(MBB, I, DL, TII.get(Metag::SUBxi), Metag::A0_2)
        .addReg(Metag::A0_2)
        .addImm(Below)
        .setMIFlag(Flag);
    Base = Metag::A0_2;
    Offset = 0;
  }
  if (Opc == Metag::SETD)
    BuildMI(MBB, I, DL, TII.get(Opc))
        .addReg(Metag::A0FrP)
        .addReg(Base)
        .addImm(Offset)
        .setMIFlag(Flag);
  else
    BuildMI(MBB, I, DL, TII.get(Opc), Metag::A0FrP)
        .addReg(Base)
        .addImm(Offset)
        .setMIFlag(Flag);
}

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
  MachineBasicBlock::iterator I = MBB.begin();
  DebugLoc DL;
  BuildMI(MBB, I, DL, TII.get(Metag::ADDxi), Metag::A0StP)
      .addReg(Metag::A0StP)
      .addImm(StackSize)
      .setMIFlag(MachineInstr::FrameSetup);
  if (!hasFP(MF))
    return;

  // Keep the caller's frame pointer, then point ours at the frame's base.
  int FI = MF.getInfo<MetagMachineFunctionInfo>()->getFramePointerSaveIndex();
  accessFramePointerSlot(MBB, I, DL, TII, Metag::SETD,
                         StackSize - MFI.getObjectOffset(FI),
                         MachineInstr::FrameSetup);
  BuildMI(MBB, I, DL, TII.get(Metag::MOVrr), Metag::A0FrP)
      .addReg(Metag::A0StP)
      .setMIFlag(MachineInstr::FrameSetup);
  BuildMI(MBB, I, DL, TII.get(Metag::SUBxi), Metag::A0FrP)
      .addReg(Metag::A0FrP)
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
  if (hasFP(MF)) {
    // Drop the dynamic allocations: back to the top of the fixed frame,
    // where the caller's frame pointer can be reached.
    BuildMI(MBB, MBBI, DL, TII.get(Metag::MOVrr), Metag::A0StP)
        .addReg(Metag::A0FrP)
        .setMIFlag(MachineInstr::FrameDestroy);
    BuildMI(MBB, MBBI, DL, TII.get(Metag::ADDxi), Metag::A0StP)
        .addReg(Metag::A0StP)
        .addImm(StackSize)
        .setMIFlag(MachineInstr::FrameDestroy);
    int FI =
        MF.getInfo<MetagMachineFunctionInfo>()->getFramePointerSaveIndex();
    accessFramePointerSlot(MBB, MBBI, DL, TII, Metag::GETD,
                           StackSize - MFI.getObjectOffset(FI),
                           MachineInstr::FrameDestroy);
  }
  BuildMI(MBB, MBBI, DL, TII.get(Metag::SUBxi), Metag::A0StP)
      .addReg(Metag::A0StP)
      .addImm(StackSize)
      .setMIFlag(MachineInstr::FrameDestroy);
}

// Without a frame pointer the outgoing-argument area is part of the frame
// and the call-frame pseudos need no code.  With one, a call that has stack
// arguments raises the stack pointer for them and lowers it afterwards.
MachineBasicBlock::iterator MetagFrameLowering::eliminateCallFramePseudoInstr(
    MachineFunction &MF, MachineBasicBlock &MBB,
    MachineBasicBlock::iterator I) const {
  int64_t Amount = I->getOperand(0).getImm();
  if (!hasReservedCallFrame(MF) && Amount != 0) {
    const TargetInstrInfo &TII = *MF.getSubtarget().getInstrInfo();
    bool Setup = I->getOpcode() == TII.getCallFrameSetupOpcode();
    BuildMI(MBB, I, I->getDebugLoc(),
            TII.get(Setup ? Metag::ADDxi : Metag::SUBxi), Metag::A0StP)
        .addReg(Metag::A0StP)
        .addImm(alignTo(Amount, getStackAlign()));
  }
  return MBB.erase(I);
}
