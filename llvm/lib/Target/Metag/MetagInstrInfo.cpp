//===-- MetagInstrInfo.cpp - Metag instruction information ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "MetagInstrInfo.h"
#include "MCTargetDesc/MetagMCTargetDesc.h"
#include "MetagSubtarget.h"
#include "llvm/CodeGen/MachineFrameInfo.h"
#include "llvm/CodeGen/MachineInstrBuilder.h"
#include "llvm/Support/ErrorHandling.h"

using namespace llvm;

#define GET_INSTRINFO_CTOR_DTOR
#include "MetagGenInstrInfo.inc"

void MetagInstrInfo::anchor() {}

MetagInstrInfo::MetagInstrInfo(const MetagSubtarget &STI)
    : MetagGenInstrInfo(STI, RI, Metag::ADJCALLSTACKDOWN,
                        Metag::ADJCALLSTACKUP),
      RI() {}

// MOV copies between any two registers, in the same unit or across units.
void MetagInstrInfo::copyPhysReg(MachineBasicBlock &MBB,
                                 MachineBasicBlock::iterator I,
                                 const DebugLoc &DL, Register DestReg,
                                 Register SrcReg, bool KillSrc,
                                 bool RenamableDest, bool RenamableSrc) const {
  if (Metag::DPairRegClass.contains(DestReg, SrcReg)) {
    const TargetRegisterInfo &TRI = getRegisterInfo();
    for (unsigned Sub : {Metag::sub_lo, Metag::sub_hi})
      BuildMI(MBB, I, DL, get(Metag::MOVrr), TRI.getSubReg(DestReg, Sub))
          .addReg(TRI.getSubReg(SrcReg, Sub), getKillRegState(KillSrc));
    return;
  }
  BuildMI(MBB, I, DL, get(Metag::MOVrr), DestReg)
      .addReg(SrcReg, getKillRegState(KillSrc));
}

void MetagInstrInfo::storeRegToStackSlot(
    MachineBasicBlock &MBB, MachineBasicBlock::iterator MI, Register SrcReg,
    bool isKill, int FrameIdx, const TargetRegisterClass *RC, Register VReg,
    MachineInstr::MIFlag Flags) const {
  DebugLoc DL;
  if (MI != MBB.end())
    DL = MI->getDebugLoc();
  MachineFunction &MF = *MBB.getParent();
  MachineFrameInfo &MFI = MF.getFrameInfo();
  MachineMemOperand *MMO = MF.getMachineMemOperand(
      MachinePointerInfo::getFixedStack(MF, FrameIdx),
      MachineMemOperand::MOStore, MFI.getObjectSize(FrameIdx),
      MFI.getObjectAlign(FrameIdx));
  bool Pair = RC == &Metag::DPairRegClass;
  BuildMI(MBB, MI, DL, get(Pair ? Metag::SETL : Metag::SETD))
      .addReg(SrcReg, getKillRegState(isKill))
      .addFrameIndex(FrameIdx)
      .addImm(0)
      .addMemOperand(MMO)
      .setMIFlag(Flags);
}

void MetagInstrInfo::loadRegFromStackSlot(MachineBasicBlock &MBB,
                                          MachineBasicBlock::iterator MI,
                                          Register DestReg, int FrameIdx,
                                          const TargetRegisterClass *RC,
                                          Register VReg, unsigned SubReg,
                                          MachineInstr::MIFlag Flags) const {
  DebugLoc DL;
  if (MI != MBB.end())
    DL = MI->getDebugLoc();
  MachineFunction &MF = *MBB.getParent();
  MachineFrameInfo &MFI = MF.getFrameInfo();
  MachineMemOperand *MMO = MF.getMachineMemOperand(
      MachinePointerInfo::getFixedStack(MF, FrameIdx),
      MachineMemOperand::MOLoad, MFI.getObjectSize(FrameIdx),
      MFI.getObjectAlign(FrameIdx));
  bool Pair = RC == &Metag::DPairRegClass;
  BuildMI(MBB, MI, DL, get(Pair ? Metag::GETL : Metag::GETD), DestReg)
      .addFrameIndex(FrameIdx)
      .addImm(0)
      .addMemOperand(MMO)
      .setMIFlag(Flags);
}

Register MetagInstrInfo::isLoadFromStackSlot(const MachineInstr &MI,
                                             int &FrameIndex) const {
  if (MI.getOpcode() == Metag::GETD && MI.getOperand(1).isFI() &&
      MI.getOperand(2).isImm() && MI.getOperand(2).getImm() == 0) {
    FrameIndex = MI.getOperand(1).getIndex();
    return MI.getOperand(0).getReg();
  }
  return Register();
}

Register MetagInstrInfo::isStoreToStackSlot(const MachineInstr &MI,
                                            int &FrameIndex) const {
  if (MI.getOpcode() == Metag::SETD && MI.getOperand(1).isFI() &&
      MI.getOperand(2).isImm() && MI.getOperand(2).getImm() == 0) {
    FrameIndex = MI.getOperand(1).getIndex();
    return MI.getOperand(0).getReg();
  }
  return Register();
}

// The unit of a physical register: 0 for D0, 1 for D1, 2 and 3 for the
// address units, 4 for anything else; -1 for a virtual register.
static int unitOf(const MachineInstr &MI, unsigned OpNo) {
  const MachineOperand &MO = MI.getOperand(OpNo);
  if (!MO.isReg() || !MO.getReg().isPhysical())
    return -1;
  const TargetRegisterInfo *TRI =
      MI.getMF()->getSubtarget().getRegisterInfo();
  unsigned Enc = TRI->getEncodingValue(MO.getReg());
  return Enc < 64 ? int(Enc >> 4) : 4;
}

static bool sameUnit(const MachineInstr &MI, unsigned A, unsigned B) {
  int UA = unitOf(MI, A), UB = unitOf(MI, B);
  return UA < 0 || UB < 0 || UA == UB;
}

const char *llvm::Metag::unitError(const MachineInstr &MI) {
  switch (MI.getOpcode()) {
  default:
    return nullptr;
  case Metag::LSLrr:
  case Metag::LSRrr:
  case Metag::ASRrr:
  case Metag::LSLrrS:
  case Metag::LSRrrS:
  case Metag::ASRrrS:
    if (!sameUnit(MI, 1, 2))
      return "a shift by a register needs both sources in one unit";
    return nullptr;
  case Metag::XSDB:
  case Metag::XSDW:
  case Metag::ABS:
    if (!sameUnit(MI, 0, 1))
      return "sign extension and ABS need source and destination in one "
             "unit";
    return nullptr;
  case Metag::GETDrr:
  case Metag::GETWrr:
  case Metag::GETBrr:
    if (!sameUnit(MI, 1, 2))
      return "a register index needs the base in its unit";
    return nullptr;
  case Metag::MIN:
  case Metag::MAX:
    if (!sameUnit(MI, 0, 1) || !sameUnit(MI, 1, 2))
      return "MIN and MAX need their three registers in one unit";
    return nullptr;
  case Metag::ADDcc:
  case Metag::SUBcc:
  case Metag::ORcc:
  case Metag::XORcc:
    // (Before register allocation the two are tied virtual registers.)
    if (MI.getOperand(0).getReg().isPhysical() &&
        MI.getOperand(0).getReg() != MI.getOperand(1).getReg())
      return "a conditional form with a constant needs destination = source";
    return nullptr;
  case Metag::PUSH1:
  case Metag::POP1: {
    // D0.n with D1.n of the same n.
    const MachineOperand &A = MI.getOperand(0), &B = MI.getOperand(1);
    if (!A.getReg().isPhysical() || !B.getReg().isPhysical())
      return nullptr;
    const TargetRegisterInfo *TRI =
        MI.getMF()->getSubtarget().getRegisterInfo();
    if (TRI->getEncodingValue(B.getReg()) !=
            TRI->getEncodingValue(A.getReg()) + 16 ||
        unitOf(MI, 0) != 0)
      return "a 64-bit pair is D0.n with D1.n of the same n";
    return nullptr;
  }
  }
}

// The 16-bit immediate of ADD/SUB is zero-extended here, and ADDT/SUBT add
// (subtract) their immediate shifted left by 16, so the two halves of the
// magnitude go separately.  The register moves in one direction only, so
// a stack pointer never passes its final value on the way.
void llvm::Metag::adjustReg(MachineBasicBlock &MBB,
                            MachineBasicBlock::iterator I, const DebugLoc &DL,
                            const TargetInstrInfo &TII, Register Reg,
                            int64_t Amount, MachineInstr::MIFlag Flag) {
  bool Sub = Amount < 0;
  uint64_t Mag = Sub ? -(uint64_t)Amount : (uint64_t)Amount;
  if (Mag >> 32)
    reportFatalUsageError("Metag: stack adjustment does not fit in 32 bits");
  if (uint64_t Lo = Mag & 0xffff)
    BuildMI(MBB, I, DL, TII.get(Sub ? Metag::SUBxi : Metag::ADDxi), Reg)
        .addReg(Reg)
        .addImm(Lo)
        .setMIFlag(Flag);
  if (uint64_t Hi = Mag >> 16)
    BuildMI(MBB, I, DL, TII.get(Sub ? Metag::SUBTxi : Metag::ADDTxi), Reg)
        .addReg(Reg)
        .addImm(Hi)
        .setMIFlag(Flag);
}

unsigned llvm::Metag::adjustRegCost(int64_t Amount) {
  uint64_t Mag = Amount < 0 ? -(uint64_t)Amount : (uint64_t)Amount;
  return ((Mag & 0xffff) != 0) + ((Mag >> 16) != 0);
}

bool MetagInstrInfo::verifyInstruction(const MachineInstr &MI,
                                       StringRef &ErrInfo) const {
  if (const char *Err = Metag::unitError(MI)) {
    ErrInfo = Err;
    return false;
  }
  return true;
}

unsigned MetagInstrInfo::getInstSizeInBytes(const MachineInstr &MI) const {
  if (MI.isMetaInstruction())
    return 0;
  return MI.getDesc().getSize();
}

bool MetagInstrInfo::reverseBranchCondition(
    SmallVectorImpl<MachineOperand> &Cond) const {
  assert(Cond.size() == 1 && "invalid branch condition");
  int64_t CC;
  switch (Cond[0].getImm()) {
  default:
    llvm_unreachable("invalid branch condition");
  case MetagCC::RPT:
    CC = MetagCC::RPTZ;
    break;
  case MetagCC::RPTZ:
    CC = MetagCC::RPT;
    break;
  case MetagCC::EQ:
    CC = MetagCC::NE;
    break;
  case MetagCC::NE:
    CC = MetagCC::EQ;
    break;
  case MetagCC::LT:
    CC = MetagCC::GE;
    break;
  case MetagCC::GE:
    CC = MetagCC::LT;
    break;
  case MetagCC::GT:
    CC = MetagCC::LE;
    break;
  case MetagCC::LE:
    CC = MetagCC::GT;
    break;
  case MetagCC::LO:
    CC = MetagCC::HS;
    break;
  case MetagCC::HS:
    CC = MetagCC::LO;
    break;
  case MetagCC::HI:
    CC = MetagCC::LS;
    break;
  case MetagCC::LS:
    CC = MetagCC::HI;
    break;
  }
  Cond[0].setImm(CC);
  return false;
}

bool MetagInstrInfo::analyzeBranch(MachineBasicBlock &MBB,
                                   MachineBasicBlock *&TBB,
                                   MachineBasicBlock *&FBB,
                                   SmallVectorImpl<MachineOperand> &Cond,
                                   bool AllowModify) const {
  // Walk the terminators from the bottom of the block.
  MachineBasicBlock::iterator I = MBB.end();
  while (I != MBB.begin()) {
    --I;
    if (I->isDebugInstr())
      continue;

    // A non-terminator ends the scan.
    if (!isUnpredicatedTerminator(*I))
      break;

    // Returns and indirect branches cannot be analysed.
    if (!I->isBranch() || I->getOpcode() == Metag::BRIND)
      return true;

    if (I->getOpcode() == Metag::B) {
      if (!AllowModify) {
        TBB = I->getOperand(0).getMBB();
        continue;
      }

      // Anything after an unconditional branch is dead.
      MBB.erase(std::next(I), MBB.end());
      Cond.clear();
      FBB = nullptr;

      // A branch to the next block is a fall-through.
      if (MBB.isLayoutSuccessor(I->getOperand(0).getMBB())) {
        TBB = nullptr;
        I->eraseFromParent();
        I = MBB.end();
        continue;
      }

      TBB = I->getOperand(0).getMBB();
      continue;
    }

    int64_t BranchCode;
    if (I->getOpcode() == Metag::BRRPT)
      BranchCode = MetagCC::RPT;
    else if (I->getOpcode() == Metag::BRRPTZ)
      BranchCode = MetagCC::RPTZ;
    else {
      assert(I->getOpcode() == Metag::Bcc && "invalid conditional branch");
      BranchCode = I->getOperand(1).getImm();
    }

    // The first conditional branch seen.
    if (Cond.empty()) {
      FBB = TBB;
      TBB = I->getOperand(0).getMBB();
      Cond.push_back(MachineOperand::CreateImm(BranchCode));
      continue;
    }

    // A second conditional branch is only understood if it repeats the
    // first.
    assert(Cond.size() == 1);
    assert(TBB);
    if (TBB != I->getOperand(0).getMBB() || Cond[0].getImm() != BranchCode)
      return true;
  }

  return false;
}

unsigned MetagInstrInfo::removeBranch(MachineBasicBlock &MBB,
                                      int *BytesRemoved) const {
  assert(!BytesRemoved && "code size not handled");

  MachineBasicBlock::iterator I = MBB.end();
  unsigned Count = 0;
  while (I != MBB.begin()) {
    --I;
    if (I->isDebugInstr())
      continue;
    if (I->getOpcode() != Metag::B && I->getOpcode() != Metag::Bcc &&
        I->getOpcode() != Metag::BRRPT && I->getOpcode() != Metag::BRRPTZ)
      break;
    I->eraseFromParent();
    I = MBB.end();
    ++Count;
  }
  return Count;
}

unsigned MetagInstrInfo::insertBranch(MachineBasicBlock &MBB,
                                      MachineBasicBlock *TBB,
                                      MachineBasicBlock *FBB,
                                      ArrayRef<MachineOperand> Cond,
                                      const DebugLoc &DL,
                                      int *BytesAdded) const {
  assert(TBB && "insertBranch must not be told to insert a fallthrough");
  assert(Cond.size() <= 1 && "Metag branch conditions have one component");
  assert(!BytesAdded && "code size not handled");

  if (Cond.empty()) {
    assert(!FBB && "unconditional branch with two successors");
    BuildMI(&MBB, DL, get(Metag::B)).addMBB(TBB);
    return 1;
  }

  unsigned Count = 0;
  if (Cond[0].getImm() == MetagCC::RPT)
    BuildMI(&MBB, DL, get(Metag::BRRPT)).addMBB(TBB);
  else if (Cond[0].getImm() == MetagCC::RPTZ)
    BuildMI(&MBB, DL, get(Metag::BRRPTZ)).addMBB(TBB);
  else
    BuildMI(&MBB, DL, get(Metag::Bcc)).addMBB(TBB).addImm(Cond[0].getImm());
  ++Count;
  if (FBB) {
    BuildMI(&MBB, DL, get(Metag::B)).addMBB(FBB);
    ++Count;
  }
  return Count;
}
