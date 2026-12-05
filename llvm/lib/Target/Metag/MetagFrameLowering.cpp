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
// The callee-saved registers are saved as 64-bit pairs, D0.n with D1.n
// (D1RtP is D1.4 and goes with D0FrT), eight bytes a pair, at the bottom of
// the frame: one SETL or MSETL at A0StP pushes them all and raises A0StP
// past them.  A half the function does not use is pushed as it is (marked
// undef) and popped back unchanged (marked dead), since one instruction for
// the pair is no bigger than one for a word, and the allocator takes the
// callee-saved registers in pairs.  They come back either by popping pair
// by pair or with one MGETL from a scratch register, whichever is fewer
// instructions.  A function that is variadic (its unnamed register
// arguments lie at the bottom of the frame) or has a frame pointer stores
// them one by one instead.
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
#include "llvm/ADT/BitVector.h"
#include "llvm/ADT/bit.h"
#include "llvm/CodeGen/MachineInstrBuilder.h"
#include "llvm/Support/ErrorHandling.h"

using namespace llvm;

MetagFrameLowering::MetagFrameLowering(const MetagSubtarget &STI)
    : TargetFrameLowering(TargetFrameLowering::StackGrowsUp, Align(8), 0,
                          Align(8)) {}

bool MetagFrameLowering::hasFPImpl(const MachineFunction &MF) const {
  return MF.getFrameInfo().hasVarSizedObjects();
}

// The two halves of pair 4 to 7.
static const MCPhysReg PairD0[] = {Metag::D0FrT, Metag::D0_5, Metag::D0_6,
                                   Metag::D0_7};
static const MCPhysReg PairD1[] = {Metag::D1RtP, Metag::D1_5, Metag::D1_6,
                                   Metag::D1_7};

static unsigned pairOf(MCRegister Reg) {
  for (unsigned P = 0; P != 4; ++P)
    if (Reg == PairD0[P] || Reg == PairD1[P])
      return P + 4;
  llvm_unreachable("not a callee-saved register");
}

bool MetagFrameLowering::assignCalleeSavedSpillSlots(
    MachineFunction &MF, const TargetRegisterInfo *TRI,
    std::vector<CalleeSavedInfo> &CSI) const {
  auto *FuncInfo = MF.getInfo<MetagMachineFunctionInfo>();
  MachineFrameInfo &MFI = MF.getFrameInfo();
  FuncInfo->setSavedPairs(0);
  if (CSI.empty() || hasFP(MF))
    return false;
  // The pairs are pushed at the entry stack pointer, so nothing else may
  // lie there.
  for (int I = MFI.getObjectIndexBegin(); I != 0; ++I)
    if (MFI.getObjectOffset(I) + (int64_t)MFI.getObjectSize(I) > 0)
      return false;

  unsigned Pairs = 0;
  for (const CalleeSavedInfo &CS : CSI)
    Pairs |= 1u << pairOf(CS.getReg());
  for (CalleeSavedInfo &CS : CSI) {
    unsigned P = pairOf(CS.getReg());
    int64_t Offset = 8 * llvm::popcount(Pairs & ((1u << P) - 1));
    if (CS.getReg() == PairD1[P - 4])
      Offset += 4;
    CS.setFrameIdx(MFI.CreateFixedSpillStackObject(4, Offset));
  }
  // The area as a whole, so that the halves nobody asked for are counted.
  MFI.CreateFixedSpillStackObject(8 * llvm::popcount(Pairs), 0);
  FuncInfo->setSavedPairs(Pairs);
  return true;
}

// With pairs, the prologue and epilogue do the saving and restoring
// themselves, because the same instructions move the stack pointer.
bool MetagFrameLowering::spillCalleeSavedRegisters(
    MachineBasicBlock &MBB, MachineBasicBlock::iterator MI,
    ArrayRef<CalleeSavedInfo> CSI, const TargetRegisterInfo *TRI) const {
  MachineFunction &MF = *MBB.getParent();
  if (!MF.getInfo<MetagMachineFunctionInfo>()->getSavedPairs())
    return false;
  for (const CalleeSavedInfo &CS : CSI)
    if (!MBB.isLiveIn(CS.getReg()))
      MBB.addLiveIn(CS.getReg());
  return true;
}

bool MetagFrameLowering::restoreCalleeSavedRegisters(
    MachineBasicBlock &MBB, MachineBasicBlock::iterator MI,
    MutableArrayRef<CalleeSavedInfo> CSI, const TargetRegisterInfo *TRI) const {
  MachineFunction &MF = *MBB.getParent();
  return MF.getInfo<MetagMachineFunctionInfo>()->getSavedPairs() != 0;
}

// Which registers of the pairs the function really saves.
static BitVector savedRegisters(const MachineFunction &MF) {
  BitVector Saved(MF.getSubtarget().getRegisterInfo()->getNumRegs());
  for (const CalleeSavedInfo &CS : MF.getFrameInfo().getCalleeSavedInfo())
    Saved.set(CS.getReg());
  return Saved;
}

// Pushes the pairs at A0StP.
static void pushPairs(MachineBasicBlock &MBB, MachineBasicBlock::iterator I,
                      const DebugLoc &DL, const TargetInstrInfo &TII,
                      unsigned Pairs, const BitVector &Saved) {
  static const unsigned Opc[] = {Metag::PUSH1, Metag::PUSH2, Metag::PUSH3,
                                 Metag::PUSH4};
  unsigned N = llvm::popcount(Pairs);
  auto State = [&](MCRegister Reg) {
    return Saved.test(Reg) ? RegState::NoFlags : RegState::Undef;
  };
  MachineInstrBuilder MIB = BuildMI(MBB, I, DL, TII.get(Opc[N - 1]));
  for (unsigned P = 4; P != 8; ++P)
    if (Pairs & (1u << P)) {
      MIB.addReg(PairD0[P - 4], State(PairD0[P - 4]));
      if (N == 1)
        MIB.addReg(PairD1[P - 4], State(PairD1[P - 4]));
    }
  if (N != 1)
    for (unsigned P = 4; P != 8; ++P)
      if (Pairs & (1u << P))
        MIB.addReg(PairD1[P - 4], RegState::Implicit | State(PairD1[P - 4]));
  MIB.setMIFlag(MachineInstr::FrameSetup);
}

// Reloads the pairs and leaves A0StP at its entry value.  A0StP is
// StackSize above that on the way in.
static void popPairs(MachineBasicBlock &MBB, MachineBasicBlock::iterator I,
                     const DebugLoc &DL, const TargetInstrInfo &TII,
                     unsigned Pairs, const BitVector &Saved,
                     uint64_t StackSize) {
  unsigned N = llvm::popcount(Pairs);
  uint64_t Rest = StackSize - 8 * N;
  auto State = [&](MCRegister Reg) {
    return RegState::Define |
           (Saved.test(Reg) ? RegState::NoFlags : RegState::Dead);
  };
  auto Flag = MachineInstr::FrameDestroy;

  unsigned ByPops = N + (Rest != 0);
  unsigned ByMulti = N < 2 ? ~0u : StackSize <= 255 ? 3 : 4;
  if (ByPops <= ByMulti) {
    // Drop what lies above the pairs, then pop them from the top down.
    if (Rest)
      BuildMI(MBB, I, DL, TII.get(Metag::SUBxi), Metag::A0StP)
          .addReg(Metag::A0StP)
          .addImm(Rest)
          .setMIFlag(Flag);
    for (unsigned P = 8; P-- != 4;)
      if (Pairs & (1u << P))
        BuildMI(MBB, I, DL, TII.get(Metag::POP1))
            .addReg(PairD0[P - 4], State(PairD0[P - 4]))
            .addReg(PairD1[P - 4], State(PairD1[P - 4]))
            .setMIFlag(Flag);
    return;
  }

  // Point the scratch register at the pairs, load them all, and only then
  // lower the stack pointer: they stay below it until they have been read.
  if (StackSize <= 255) {
    BuildMI(MBB, I, DL, TII.get(Metag::SUBsp), Metag::A0_2)
        .addReg(Metag::A0StP)
        .addImm(StackSize)
        .setMIFlag(Flag);
  } else {
    BuildMI(MBB, I, DL, TII.get(Metag::MOVrr), Metag::A0_2)
        .addReg(Metag::A0StP)
        .setMIFlag(Flag);
    BuildMI(MBB, I, DL, TII.get(Metag::SUBxi), Metag::A0_2)
        .addReg(Metag::A0_2)
        .addImm(StackSize)
        .setMIFlag(Flag);
  }
  static const unsigned Opc[] = {0, Metag::MGETL2, Metag::MGETL3,
                                 Metag::MGETL4};
  MachineInstrBuilder MIB = BuildMI(MBB, I, DL, TII.get(Opc[N - 1]));
  for (unsigned P = 4; P != 8; ++P)
    if (Pairs & (1u << P))
      MIB.addReg(PairD0[P - 4], State(PairD0[P - 4]));
  MIB.addReg(Metag::A0_2, RegState::Define | RegState::Dead);
  MIB.addReg(Metag::A0_2, RegState::Kill);
  for (unsigned P = 4; P != 8; ++P)
    if (Pairs & (1u << P))
      MIB.addReg(PairD1[P - 4], RegState::Implicit | State(PairD1[P - 4]));
  MIB.setMIFlag(Flag);
  BuildMI(MBB, I, DL, TII.get(Metag::SUBxi), Metag::A0StP)
      .addReg(Metag::A0StP)
      .addImm(StackSize)
      .setMIFlag(Flag);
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
    reportFatalUsageError("Metag: stack frame is larger than 64K");

  MachineBasicBlock::iterator I = MBB.begin();
  DebugLoc DL;
  if (unsigned Pairs = MF.getInfo<MetagMachineFunctionInfo>()->getSavedPairs()) {
    // The push raises the stack pointer past the pairs; add the rest.
    pushPairs(MBB, I, DL, TII, Pairs, savedRegisters(MF));
    if (uint64_t Rest = StackSize - 8 * llvm::popcount(Pairs))
      BuildMI(MBB, I, DL, TII.get(Metag::ADDxi), Metag::A0StP)
          .addReg(Metag::A0StP)
          .addImm(Rest)
          .setMIFlag(MachineInstr::FrameSetup);
    return;
  }

  // Raise the stack pointer before the callee-saved registers are stored
  // below it.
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

  MachineBasicBlock::iterator MBBI = MBB.getFirstTerminator();
  DebugLoc DL = MBBI != MBB.end() ? MBBI->getDebugLoc() : DebugLoc();
  if (unsigned Pairs = MF.getInfo<MetagMachineFunctionInfo>()->getSavedPairs()) {
    popPairs(MBB, MBBI, DL, TII, Pairs, savedRegisters(MF), StackSize);
    return;
  }

  // The callee-saved registers have been reloaded by now.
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
