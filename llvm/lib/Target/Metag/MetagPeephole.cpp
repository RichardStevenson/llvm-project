//===-- MetagPeephole.cpp - Late rewrites that save instructions ----------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// Instruction selection here works in the D0 unit only and knows one way to
// test a value (CMP) and one way to choose between two (a branch around a
// copy).  This pass runs on the finished code of a function, when every
// register is a real one and the blocks are in their final order, and makes
// three rewrites, each of which removes an instruction:
//
// 1. Flags from the operation itself.  An operation whose result is compared
//    with zero, where only "equal" and "not equal" are then asked, becomes
//    its flag-setting form and the CMP goes.  An AND whose result has no
//    other use becomes TST.
//
// 2. Conditional instructions.  A conditional branch around a single
//    register copy becomes a conditional MOV.  Around a single constant
//    load, when the register already holds a constant that differs by at
//    most 255, it becomes a conditional ADD or SUB.
//
// 3. Destinations in the D1 unit.  A value that is made in a D0 register
//    only to be copied to another register (an argument in D1Ar1, D1Ar3 or
//    D1Ar5, mostly) is made in that register, where the instruction that
//    makes it allows that, and the copy goes.  A copy of a 16-bit constant
//    becomes a load of the constant, whatever else reads the first one.
//
// Everything is decided within one block (rewrite 2 looks at a block and the
// two that follow it), from the instructions themselves and the lists of
// registers live into the successor blocks.
//
//===----------------------------------------------------------------------===//

#include "MCTargetDesc/MetagMCTargetDesc.h"
#include "Metag.h"
#include "MetagSubtarget.h"
#include "llvm/ADT/SmallVector.h"
#include "llvm/CodeGen/MachineBasicBlock.h"
#include "llvm/CodeGen/MachineFunction.h"
#include "llvm/CodeGen/MachineFunctionPass.h"
#include "llvm/CodeGen/MachineInstrBuilder.h"
#include "llvm/CodeGen/MachineRegisterInfo.h"
#include "llvm/CodeGen/TargetInstrInfo.h"
#include "llvm/CodeGen/TargetSubtargetInfo.h"
#include "llvm/Support/CommandLine.h"

using namespace llvm;

#define DEBUG_TYPE "metag-peephole"

// Switches for finding which rewrite is behind a wrong result.
static cl::opt<bool> EnableFlags("metag-peephole-flags", cl::Hidden,
                                 cl::init(true),
                                 cl::desc("Fold compares with zero"));
static cl::opt<bool> EnableCondMove("metag-peephole-cmov", cl::Hidden,
                                    cl::init(true),
                                    cl::desc("Make conditional instructions"));
static cl::opt<bool> EnableRetarget("metag-peephole-retarget", cl::Hidden,
                                    cl::init(true),
                                    cl::desc("Remove copies by retargeting"));

namespace {

class MetagPeephole : public MachineFunctionPass {
public:
  static char ID;
  MetagPeephole() : MachineFunctionPass(ID) {}

  StringRef getPassName() const override { return "Metag peephole"; }
  bool runOnMachineFunction(MachineFunction &MF) override;

private:
  const TargetInstrInfo *TII = nullptr;

  bool deadAfter(MachineBasicBlock &MBB, MachineBasicBlock::iterator From,
                 Register Reg) const;
  bool foldCompares(MachineBasicBlock &MBB);
  bool makeConditional(MachineBasicBlock &A);
  bool retargetCopies(MachineBasicBlock &MBB);
};

} // end anonymous namespace

char MetagPeephole::ID = 0;

FunctionPass *llvm::createMetagPeepholePass() { return new MetagPeephole(); }

// No register here overlaps another, so a register is touched only by an
// operand that names it or by a call's clobber mask.  Inline assembly is
// taken to read and write everything.
static bool reads(const MachineInstr &MI, Register Reg) {
  if (MI.isInlineAsm())
    return true;
  for (const MachineOperand &MO : MI.operands())
    if (MO.isReg() && MO.getReg() == Reg && MO.isUse() && !MO.isUndef())
      return true;
  return false;
}

static bool writes(const MachineInstr &MI, Register Reg) {
  if (MI.isInlineAsm())
    return true;
  for (const MachineOperand &MO : MI.operands()) {
    if (MO.isReg() && MO.getReg() == Reg && MO.isDef())
      return true;
    if (MO.isRegMask() && MO.clobbersPhysReg(Reg.asMCReg()))
      return true;
  }
  return false;
}

// Whether the value Reg holds just before From is never read: every path
// writes it first, or leaves the function.
bool MetagPeephole::deadAfter(MachineBasicBlock &MBB,
                              MachineBasicBlock::iterator From,
                              Register Reg) const {
  for (MachineBasicBlock::iterator I = From, E = MBB.end(); I != E; ++I) {
    if (reads(*I, Reg))
      return false;
    if (writes(*I, Reg))
      return true;
  }
  for (const MachineBasicBlock *Succ : MBB.successors())
    if (Succ->isLiveIn(Reg))
      return false;
  return true;
}

static bool isData(Register Reg) {
  return Metag::GPRRegClass.contains(Reg) || Metag::D1RRegClass.contains(Reg);
}

static MetagCC::CondCode opposite(int64_t CC) {
  switch (CC) {
  default:
    llvm_unreachable("invalid condition");
  case MetagCC::EQ:
    return MetagCC::NE;
  case MetagCC::NE:
    return MetagCC::EQ;
  case MetagCC::LT:
    return MetagCC::GE;
  case MetagCC::GE:
    return MetagCC::LT;
  case MetagCC::GT:
    return MetagCC::LE;
  case MetagCC::LE:
    return MetagCC::GT;
  case MetagCC::LO:
    return MetagCC::HS;
  case MetagCC::HS:
    return MetagCC::LO;
  case MetagCC::HI:
    return MetagCC::LS;
  case MetagCC::LS:
    return MetagCC::HI;
  }
}

//===----------------------------------------------------------------------===//
// 1. Flags from the operation itself
//===----------------------------------------------------------------------===//

// The form of an operation that also sets the flags; 0 if there is none.
static unsigned flagSetting(unsigned Opcode) {
  switch (Opcode) {
  default:
    return 0;
  case Metag::ADDrr:
    return Metag::ADDrrS;
  case Metag::ADDri:
    return Metag::ADDriS;
  case Metag::ADDri8:
    return Metag::ADDri8S;
  case Metag::SUBrr:
    return Metag::SUBrrS;
  case Metag::SUBri:
    return Metag::SUBriS;
  case Metag::SUBri8:
    return Metag::SUBri8S;
  case Metag::ANDrr:
    return Metag::ANDrrS;
  case Metag::ANDri:
    return Metag::ANDriS;
  case Metag::ANDri8:
    return Metag::ANDri8S;
  case Metag::ORrr:
    return Metag::ORrrS;
  case Metag::ORri:
    return Metag::ORriS;
  case Metag::XORrr:
    return Metag::XORrrS;
  case Metag::XORri:
    return Metag::XORriS;
  case Metag::LSLrr:
    return Metag::LSLrrS;
  case Metag::LSLri:
    return Metag::LSLri8S;
  case Metag::LSRrr:
    return Metag::LSRrrS;
  case Metag::LSRri:
    return Metag::LSRri8S;
  case Metag::ASRrr:
    return Metag::ASRrrS;
  case Metag::ASRri:
    return Metag::ASRri8S;
  case Metag::NEG:
    return Metag::NEGS;
  }
}

// The condition a reader of the flags asks for, or INVALID if MI is not one
// of the instructions with a condition operand.
static int64_t conditionOf(const MachineInstr &MI) {
  switch (MI.getOpcode()) {
  default:
    return MetagCC::INVALID;
  case Metag::Bcc:
    return MI.getOperand(1).getImm();
  case Metag::MOVcc:
  case Metag::ADDcc:
  case Metag::SUBcc:
    return MI.getOperand(3).getImm();
  }
}

bool MetagPeephole::foldCompares(MachineBasicBlock &MBB) {
  bool Changed = false;
  for (MachineBasicBlock::iterator It = MBB.begin(); It != MBB.end();) {
    MachineInstr &Cmp = *It++;
    if (Cmp.getOpcode() != Metag::CMPri || !Cmp.getOperand(1).isImm() ||
        Cmp.getOperand(1).getImm() != 0)
      continue;
    Register R = Cmp.getOperand(0).getReg();

    // Every reader of these flags must ask only whether the value was
    // zero: the flag-setting forms give the other flags a different
    // meaning from a comparison with zero.
    bool Usable = true, Overwritten = false;
    for (MachineBasicBlock::iterator U = It; U != MBB.end(); ++U) {
      if (reads(*U, Metag::CC)) {
        int64_t CC = conditionOf(*U);
        if (CC != MetagCC::EQ && CC != MetagCC::NE) {
          Usable = false;
          break;
        }
      }
      if (writes(*U, Metag::CC)) {
        Overwritten = true;
        break;
      }
    }
    if (Usable && !Overwritten)
      for (const MachineBasicBlock *Succ : MBB.successors())
        if (Succ->isLiveIn(Metag::CC))
          Usable = false;
    if (!Usable)
      continue;

    // The instruction that made R, with the flags untouched from there to
    // the comparison.
    MachineInstr *Def = nullptr;
    bool ReadBetween = false;
    for (MachineBasicBlock::iterator J = Cmp.getIterator();
         J != MBB.begin();) {
      --J;
      if (writes(*J, R)) {
        Def = &*J;
        break;
      }
      if (reads(*J, Metag::CC) || writes(*J, Metag::CC))
        break;
      if (reads(*J, R))
        ReadBetween = true;
    }
    if (!Def)
      continue;
    unsigned Opcode = Def->getOpcode();
    unsigned NewOpcode = flagSetting(Opcode);
    if (!NewOpcode || !Def->getOperand(0).isReg() ||
        Def->getOperand(0).getReg() != R)
      continue;

    // An AND made only for this comparison is a TST.  The immediate form
    // is used for the values that both instructions take unextended.
    bool IsAnd = Opcode == Metag::ANDrr || Opcode == Metag::ANDri ||
                 Opcode == Metag::ANDri8;
    bool TestOnly = IsAnd && !ReadBetween && deadAfter(MBB, It, R);
    if (TestOnly && Opcode != Metag::ANDrr) {
      int64_t Imm = Def->getOperand(2).getImm();
      TestOnly = Imm >= 0 && Imm <= 65535;
    }
    if (TestOnly) {
      MachineOperand A = Def->getOperand(1), B = Def->getOperand(2);
      BuildMI(MBB, Def, Def->getDebugLoc(),
              TII->get(Opcode == Metag::ANDrr ? Metag::TSTrr : Metag::TSTri))
          .add(A)
          .add(B);
      Def->eraseFromParent();
    } else {
      Def->setDesc(TII->get(NewOpcode));
      Def->addOperand(MachineOperand::CreateReg(Metag::CC, /*isDef=*/true,
                                                /*isImp=*/true));
    }
    Cmp.eraseFromParent();
    Changed = true;
  }
  return Changed;
}

//===----------------------------------------------------------------------===//
// 2. Conditional instructions
//===----------------------------------------------------------------------===//

// A ends "Bcc L", the next block B holds one instruction and falls into L:
//
//   A:  ...                A:  ...
//       Bcc L                  MOV!cc x, y
//   B:  MOV x, y      =>   L:  ...
//   L:  ...
bool MetagPeephole::makeConditional(MachineBasicBlock &A) {
  MachineFunction &MF = *A.getParent();
  if (A.empty() || A.back().getOpcode() != Metag::Bcc ||
      A.getFirstTerminator() != A.back().getIterator() || A.succ_size() != 2)
    return false;
  MachineInstr &Br = A.back();
  MachineBasicBlock *L = Br.getOperand(0).getMBB();
  MachineFunction::iterator BI = std::next(A.getIterator());
  if (BI == MF.end())
    return false;
  MachineBasicBlock *B = &*BI;
  MachineFunction::iterator LI = std::next(BI);
  if (LI == MF.end() || &*LI != L || B == L || !A.isSuccessor(B) ||
      B->pred_size() != 1 || B->succ_size() != 1 || *B->succ_begin() != L ||
      B->size() != 1 || B->hasAddressTaken() || B->isEHPad())
    return false;

  MachineInstr &X = B->front();
  MetagCC::CondCode CC = opposite(Br.getOperand(1).getImm());
  const DebugLoc &DL = X.getDebugLoc();

  if (X.getOpcode() == Metag::MOVrr) {
    Register Dst = X.getOperand(0).getReg(), Src = X.getOperand(1).getReg();
    if (!isData(Dst) || !isData(Src) || Dst == Src)
      return false;
    BuildMI(A, Br, DL, TII->get(Metag::MOVcc), Dst)
        .addReg(Dst, L->isLiveIn(Dst) ? RegState::NoFlags : RegState::Undef)
        .addReg(Src)
        .addImm(CC);
  } else if (X.getOpcode() == Metag::MOVri) {
    // The register must hold a known constant when the branch is reached.
    Register Dst = X.getOperand(0).getReg();
    if (!X.getOperand(1).isImm() || !Metag::GPRRegClass.contains(Dst))
      return false;
    MachineInstr *Before = nullptr;
    for (MachineBasicBlock::iterator J = Br.getIterator(); J != A.begin();) {
      --J;
      if (writes(*J, Dst)) {
        Before = &*J;
        break;
      }
    }
    if (!Before || Before->getOpcode() != Metag::MOVri ||
        !Before->getOperand(1).isImm())
      return false;
    int64_t Diff =
        X.getOperand(1).getImm() - Before->getOperand(1).getImm();
    if (Diff == 0 || Diff > 255 || Diff < -255)
      return false;
    BuildMI(A, Br, DL, TII->get(Diff > 0 ? Metag::ADDcc : Metag::SUBcc), Dst)
        .addReg(Dst)
        .addImm(Diff > 0 ? Diff : -Diff)
        .addImm(CC);
  } else {
    return false;
  }

  Br.eraseFromParent();
  A.removeSuccessor(B, /*NormalizeSuccProbs=*/true);
  B->removeSuccessor(L);
  B->eraseFromParent();
  return true;
}

//===----------------------------------------------------------------------===//
// 3. Destinations in the D1 unit
//===----------------------------------------------------------------------===//

namespace {
struct Retarget {
  unsigned Opcode = 0; // the form to use, 0 if the instruction cannot
  bool Tied = false;   // operand 1 is the same register as the result
};
} // end anonymous namespace

// How an instruction whose result is in a D0 register can put it in To.
static Retarget retarget(unsigned Opcode, Register To) {
  bool D0 = Metag::GPRRegClass.contains(To);
  switch (Opcode) {
  default:
    return {};
  // Any unit.
  case Metag::MOVrr:
  case Metag::GETD:
  case Metag::SUBsp:
  case Metag::MOVxi:
  case Metag::MOVTxi:
  case Metag::MOVThx:
  case Metag::GETWx:
  case Metag::GETBx:
    return {Opcode, false};
  case Metag::ADDxi:
  case Metag::SUBxi:
  case Metag::ADDlox:
    return {Opcode, true};
  // Forms selected for the D0 unit that have a twin for any unit.
  case Metag::MOVri:
    return {D0 ? Opcode : unsigned(Metag::MOVxi), false};
  case Metag::MOVTri:
    return {D0 ? Opcode : unsigned(Metag::MOVTxi), false};
  case Metag::MOVThi:
    return {D0 ? Opcode : unsigned(Metag::MOVThx), false};
  case Metag::GETW:
    return {D0 ? Opcode : unsigned(Metag::GETWx), false};
  case Metag::GETB:
    return {D0 ? Opcode : unsigned(Metag::GETBx), false};
  case Metag::ADDlo:
    return {D0 ? Opcode : unsigned(Metag::ADDlox), true};
  case Metag::ADDri:
    return {D0 ? Opcode : unsigned(Metag::ADDxi), true};
  case Metag::SUBri:
    return {D0 ? Opcode : unsigned(Metag::SUBxi), true};
  // D0 only.
  case Metag::ANDri:
  case Metag::ORri:
  case Metag::XORri:
  case Metag::MULDri:
    return {D0 ? Opcode : 0u, true};
  case Metag::ADDrr:
  case Metag::SUBrr:
  case Metag::ANDrr:
  case Metag::ORrr:
  case Metag::XORrr:
  case Metag::MULDrr:
  case Metag::ADDri8:
  case Metag::SUBri8:
  case Metag::ANDri8:
  case Metag::NEG:
  case Metag::LSLrr:
  case Metag::LSLri:
  case Metag::LSRrr:
  case Metag::LSRri:
  case Metag::ASRrr:
  case Metag::ASRri:
  case Metag::XSDB:
  case Metag::XSDW:
    return {D0 ? Opcode : 0u, false};
  }
}

bool MetagPeephole::retargetCopies(MachineBasicBlock &MBB) {
  bool Changed = false;
  for (MachineBasicBlock::iterator It = MBB.begin(); It != MBB.end();) {
    MachineInstr &Copy = *It++;
    if (Copy.getOpcode() != Metag::MOVrr)
      continue;
    Register To = Copy.getOperand(0).getReg();
    Register From = Copy.getOperand(1).getReg();
    if (!isData(To) || !Metag::GPRRegClass.contains(From) || To == From)
      continue;

    // A copy of a constant is that constant, which costs the same and
    // leaves the first load without a reader when every reader was a copy.
    MachineInstr *Def = nullptr;
    for (MachineBasicBlock::iterator J = Copy.getIterator();
         J != MBB.begin();) {
      --J;
      if (writes(*J, From)) {
        Def = &*J;
        break;
      }
    }
    if (Def && Def->getOpcode() == Metag::MOVri &&
        Def->getOperand(1).isImm()) {
      BuildMI(MBB, Copy, Copy.getDebugLoc(),
              TII->get(Metag::GPRRegClass.contains(To) ? Metag::MOVri
                                                       : Metag::MOVxi),
              To)
          .addImm(Def->getOperand(1).getImm());
      Copy.eraseFromParent();
      if (deadAfter(MBB, std::next(Def->getIterator()), From))
        Def->eraseFromParent();
      Changed = true;
      continue;
    }

    if (!deadAfter(MBB, It, From))
      continue;

    // Walk back to the instruction that made the value: one that writes
    // From without it being an input, perhaps through instructions that
    // change From in place.  Nothing on the way may use From otherwise, or
    // touch To, whose new value will exist from that instruction on.
    SmallVector<MachineInstr *, 4> Chain;
    bool Found = false;
    for (MachineBasicBlock::iterator J = Copy.getIterator();
         J != MBB.begin();) {
      --J;
      if (J->isDebugInstr())
        continue;
      if (!writes(*J, From)) {
        if (reads(*J, From) || reads(*J, To) || writes(*J, To))
          break;
        continue;
      }
      Retarget R = retarget(J->getOpcode(), To);
      if (!R.Opcode || writes(*J, To) || !J->getOperand(0).isReg() ||
          J->getOperand(0).getReg() != From)
        break;
      Chain.push_back(&*J);
      if (!R.Tied) {
        Found = true;
        break;
      }
      if (reads(*J, To))
        break;
    }
    if (!Found)
      continue;

    for (MachineInstr *MI : Chain) {
      Retarget R = retarget(MI->getOpcode(), To);
      MI->setDesc(TII->get(R.Opcode));
      MI->getOperand(0).setReg(To);
      MI->getOperand(0).setIsDead(false);
      if (R.Tied) {
        MI->getOperand(1).setReg(To);
        MI->getOperand(1).setIsKill(false);
      }
    }
    // A copy of To that came back to To is nothing.
    MachineInstr *First = Chain.back();
    if (First->getOpcode() == Metag::MOVrr &&
        First->getOperand(1).getReg() == To)
      First->eraseFromParent();
    Copy.eraseFromParent();
    Changed = true;
  }
  return Changed;
}

bool MetagPeephole::runOnMachineFunction(MachineFunction &MF) {
  if (skipFunction(MF.getFunction()) || !MF.getRegInfo().tracksLiveness())
    return false;
  TII = MF.getSubtarget().getInstrInfo();

  bool Changed = false;
  if (EnableFlags)
    for (MachineBasicBlock &MBB : MF)
      Changed |= foldCompares(MBB);
  if (EnableCondMove)
    for (MachineBasicBlock &MBB : MF)
      while (makeConditional(MBB))
        Changed = true;
  if (EnableRetarget)
    for (MachineBasicBlock &MBB : MF)
      Changed |= retargetCopies(MBB);
  return Changed;
}
