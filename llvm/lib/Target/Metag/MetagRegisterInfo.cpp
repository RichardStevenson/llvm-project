//===-- MetagRegisterInfo.cpp - Metag register information ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// Stack objects are addressed from the stack pointer with negative offsets:
// the stack grows towards higher addresses and A0StP points just above the
// frame.  A function with a frame pointer addresses them from A0FrP, which
// holds the entry value of A0StP, instead.
//
//===----------------------------------------------------------------------===//

#include "MetagRegisterInfo.h"
#include "MCTargetDesc/MetagInstPrinter.h"
#include "MCTargetDesc/MetagMCTargetDesc.h"
#include "MetagFrameLowering.h"
#include "MetagInstrInfo.h"
#include "llvm/ADT/BitVector.h"
#include "llvm/CodeGen/MachineFrameInfo.h"
#include "llvm/CodeGen/MachineFunction.h"
#include "llvm/CodeGen/MachineInstrBuilder.h"
#include "llvm/CodeGen/MachineRegisterInfo.h"
#include "llvm/CodeGen/TargetInstrInfo.h"
#include "llvm/CodeGen/TargetSubtargetInfo.h"
#include "llvm/Support/ErrorHandling.h"

using namespace llvm;

#define DEBUG_TYPE "metag-reg-info"

#define GET_REGINFO_TARGET_DESC
#include "MetagGenRegisterInfo.inc"

MetagRegisterInfo::MetagRegisterInfo() : MetagGenRegisterInfo(Metag::D1RtP) {}

const MCPhysReg *
MetagRegisterInfo::getCalleeSavedRegs(const MachineFunction *MF) const {
  return CSR_Metag_SaveList;
}

const uint32_t *
MetagRegisterInfo::getCallPreservedMask(const MachineFunction &MF,
                                        CallingConv::ID) const {
  return CSR_Metag_RegMask;
}

const uint32_t *MetagRegisterInfo::getNoPreservedMask() const {
  return CSR_NoRegs_RegMask;
}

BitVector MetagRegisterInfo::getReservedRegs(const MachineFunction &MF) const {
  BitVector Reserved(getNumRegs());
  Reserved.set(Metag::A0StP);
  Reserved.set(Metag::A0FrP);
  Reserved.set(Metag::A0_2); // frame-offset scratch
  Reserved.set(Metag::A0_3);
  Reserved.set(Metag::A1GbP);
  Reserved.set(Metag::A1LbP);
  Reserved.set(Metag::A1_2);
  Reserved.set(Metag::A1_3);
  Reserved.set(Metag::PC);
  Reserved.set(Metag::TXRPT);
  return Reserved;
}

const TargetRegisterClass *
MetagRegisterInfo::getPointerRegClass(unsigned Kind) const {
  return &Metag::DRRegClass;
}

// Offset range that GETx/SETx accept from the stack or frame pointer: a
// 12-bit field scaled by the access size.
static bool isLegalSPOffset(unsigned Opc, int64_t Off) {
  int64_t Scale;
  switch (Opc) {
  case Metag::GETL:
  case Metag::SETL:
    Scale = 8;
    break;
  case Metag::GETD:
  case Metag::SETD:
    Scale = 4;
    break;
  case Metag::GETW:
  case Metag::SETW:
    Scale = 2;
    break;
  case Metag::GETB:
  case Metag::SETB:
    Scale = 1;
    break;
  default:
    llvm_unreachable("unexpected instruction with a frame index");
  }
  return Off % Scale == 0 && Off >= -2048 * Scale && Off < 2048 * Scale;
}

bool MetagRegisterInfo::eliminateFrameIndex(MachineBasicBlock::iterator II,
                                            int SPAdj, unsigned FIOperandNum,
                                            RegScavenger *RS) const {
  MachineInstr &MI = *II;
  MachineBasicBlock &MBB = *MI.getParent();
  MachineFunction &MF = *MBB.getParent();
  const MachineFrameInfo &MFI = MF.getFrameInfo();
  const TargetInstrInfo &TII = *MF.getSubtarget().getInstrInfo();
  DebugLoc DL = MI.getDebugLoc();

  int FI = MI.getOperand(FIOperandNum).getIndex();
  // Object offsets count up from the stack pointer at entry, which is what
  // A0FrP holds; without a frame pointer A0StP is StackSize above that for
  // the whole function body.
  bool HasFP = getFrameLowering(MF)->hasFP(MF);
  Register Base = HasFP ? Metag::A0FrP : Metag::A0StP;
  int64_t Offset = MFI.getObjectOffset(FI) +
                   MI.getOperand(FIOperandNum + 1).getImm();
  if (!HasFP)
    Offset -= (int64_t)MFI.getStackSize();
  // Offsets beyond 16 bits (frames over 64K) take ADDT/SUBT as well as
  // ADD/SUB below: see Metag::adjustReg.

  if (MI.getOpcode() == Metag::LEAFI) {
    Register Dst = MI.getOperand(0).getReg();
    if (Offset < 0 && Offset >= -255) {
      BuildMI(MBB, II, DL, TII.get(Metag::SUBsp), Dst)
          .addReg(Base)
          .addImm(-Offset);
    } else {
      BuildMI(MBB, II, DL, TII.get(Metag::MOVrr), Dst).addReg(Base);
      Metag::adjustReg(MBB, II, DL, TII, Dst, Offset);
    }
    MI.eraseFromParent();
    return true;
  }

  if (isLegalSPOffset(MI.getOpcode(), Offset)) {
    MI.getOperand(FIOperandNum).ChangeToRegister(Base, false);
    MI.getOperand(FIOperandNum + 1).ChangeToImmediate(Offset);
    return false;
  }

  // Too far or misaligned for the instruction: form the address in the
  // reserved scratch register.
  BuildMI(MBB, II, DL, TII.get(Metag::MOVrr), Metag::A0_2).addReg(Base);
  Metag::adjustReg(MBB, II, DL, TII, Metag::A0_2, Offset);
  MI.getOperand(FIOperandNum).ChangeToRegister(Metag::A0_2, false, false,
                                               /*isKill=*/true);
  MI.getOperand(FIOperandNum + 1).ChangeToImmediate(0);
  return false;
}

// A pointer with an access beyond the reach of the general 6-bit offset
// (an ADD of a constant whose result is only the base of loads and stores)
// prefers D0Ar6, D1Ar5, D0Re0 or D1Re0, from which the offset field is 12
// bits: the late peephole pass then puts the constant into the access.
bool MetagRegisterInfo::getRegAllocationHints(
    Register VirtReg, ArrayRef<MCPhysReg> Order,
    SmallVectorImpl<MCPhysReg> &Hints, const MachineFunction &MF,
    const VirtRegMap *VRM, const LiveRegMatrix *Matrix) const {
  bool Hard = TargetRegisterInfo::getRegAllocationHints(VirtReg, Order, Hints,
                                                        MF, VRM, Matrix);
  const MachineRegisterInfo &MRI = MF.getRegInfo();
  bool Far = false;
  for (const MachineInstr &Add : MRI.use_nodbg_instructions(VirtReg)) {
    unsigned Op = Add.getOpcode();
    if ((Op != Metag::ADDri8 && Op != Metag::SUBri8) ||
        Add.getOperand(1).getReg() != VirtReg || !Add.getOperand(2).isImm() ||
        !Add.getOperand(0).getReg().isVirtual())
      continue;
    Register T = Add.getOperand(0).getReg();
    int64_t C = Add.getOperand(2).getImm();
    if (Op == Metag::SUBri8)
      C = -C;
    bool AllAccesses = !MRI.use_nodbg_empty(T);
    for (const MachineInstr &U : MRI.use_nodbg_instructions(T)) {
      bool Access = U.mayLoadOrStore() && U.getNumOperands() == 3 &&
                    U.getOperand(1).isReg() && U.getOperand(1).getReg() == T &&
                    U.getOperand(2).isImm() &&
                    !(U.mayStore() && U.getOperand(0).getReg() == T);
      if (!Access) {
        AllAccesses = false;
        break;
      }
    }
    if (AllAccesses && (C < -128 || C >= 128)) {
      Far = true;
      break;
    }
  }
  if (Far)
    for (MCPhysReg R : {Metag::D0Ar6, Metag::D1Ar5, Metag::D0Re0, Metag::D1Re0})
      if (is_contained(Order, R) && !is_contained(Hints, R) &&
          !MRI.isReserved(R))
        Hints.push_back(R);
  return Hard;
}

Register MetagRegisterInfo::getFrameRegister(const MachineFunction &MF) const {
  return getFrameLowering(MF)->hasFP(MF) ? Metag::A0FrP : Metag::A0StP;
}

StringRef MetagRegisterInfo::getRegAsmName(MCRegister Reg) const {
  return MetagInstPrinter::getRegisterName(Reg);
}
