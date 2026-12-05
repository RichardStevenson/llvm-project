//===-- MetagInstrInfo.h - Metag instruction information -*- C++ -*- ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIB_TARGET_METAG_METAGINSTRINFO_H
#define LLVM_LIB_TARGET_METAG_METAGINSTRINFO_H

#include "MetagRegisterInfo.h"
#include "llvm/CodeGen/TargetInstrInfo.h"

#define GET_INSTRINFO_HEADER
#include "MetagGenInstrInfo.inc"

namespace llvm {

namespace MetagCC {
// Branch conditions of the hardware loop, beyond the flag conditions:
// BRRPT (go on while TXRPT is not zero) and BRRPTZ (the loop is done).
enum : int64_t { RPT = 64, RPTZ = 65 };
} // namespace MetagCC

class MetagSubtarget;

class MetagInstrInfo : public MetagGenInstrInfo {
  const MetagRegisterInfo RI;
  virtual void anchor();

public:
  explicit MetagInstrInfo(const MetagSubtarget &STI);

  const MetagRegisterInfo &getRegisterInfo() const { return RI; }

  void copyPhysReg(MachineBasicBlock &MBB, MachineBasicBlock::iterator I,
                   const DebugLoc &DL, Register DestReg, Register SrcReg,
                   bool KillSrc, bool RenamableDest = false,
                   bool RenamableSrc = false) const override;

  void storeRegToStackSlot(
      MachineBasicBlock &MBB, MachineBasicBlock::iterator MI, Register SrcReg,
      bool isKill, int FrameIndex, const TargetRegisterClass *RC, Register VReg,
      MachineInstr::MIFlag Flags = MachineInstr::NoFlags) const override;
  void loadRegFromStackSlot(
      MachineBasicBlock &MBB, MachineBasicBlock::iterator MI, Register DestReg,
      int FrameIdx, const TargetRegisterClass *RC, Register VReg,
      unsigned SubReg = 0,
      MachineInstr::MIFlag Flags = MachineInstr::NoFlags) const override;

  Register isLoadFromStackSlot(const MachineInstr &MI,
                               int &FrameIndex) const override;
  Register isStoreToStackSlot(const MachineInstr &MI,
                              int &FrameIndex) const override;

  unsigned getInstSizeInBytes(const MachineInstr &MI) const override;

  bool verifyInstruction(const MachineInstr &MI,
                         StringRef &ErrInfo) const override;

  bool
  reverseBranchCondition(SmallVectorImpl<MachineOperand> &Cond) const override;
  bool analyzeBranch(MachineBasicBlock &MBB, MachineBasicBlock *&TBB,
                     MachineBasicBlock *&FBB,
                     SmallVectorImpl<MachineOperand> &Cond,
                     bool AllowModify) const override;
  unsigned removeBranch(MachineBasicBlock &MBB,
                        int *BytesRemoved = nullptr) const override;
  unsigned insertBranch(MachineBasicBlock &MBB, MachineBasicBlock *TBB,
                        MachineBasicBlock *FBB, ArrayRef<MachineOperand> Cond,
                        const DebugLoc &DL,
                        int *BytesAdded = nullptr) const override;
};

namespace Metag {
// Why the registers of MI break a unit rule of the instruction set (a shift
// by a register with its sources in two units, say), or null.  Only
// physical registers are checked.
const char *unitError(const MachineInstr &MI);

// Adds Amount to the physical register Reg in place (subtracts it when it
// is negative): ADD or SUB for the low half, ADDT or SUBT for the high
// half, nothing at all for zero.  The magnitude must be below 2^32.  Any
// unit; Reg is source and result, so no scratch register is needed.
void adjustReg(MachineBasicBlock &MBB, MachineBasicBlock::iterator I,
               const DebugLoc &DL, const TargetInstrInfo &TII, Register Reg,
               int64_t Amount,
               MachineInstr::MIFlag Flag = MachineInstr::NoFlags);
// How many instructions adjustReg emits for Amount (0, 1 or 2).
unsigned adjustRegCost(int64_t Amount);
} // namespace Metag

} // namespace llvm

#endif // LLVM_LIB_TARGET_METAG_METAGINSTRINFO_H
