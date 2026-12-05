//===-- MetagISelDAGToDAG.cpp - Metag instruction selector ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "Metag.h"
#include "MetagSelectionDAGInfo.h"
#include "MetagTargetMachine.h"
#include "llvm/CodeGen/SelectionDAG.h"
#include "llvm/CodeGen/SelectionDAGISel.h"
#include "llvm/Support/Debug.h"
#include "llvm/Support/raw_ostream.h"

using namespace llvm;

#define DEBUG_TYPE "metag-isel"
#define PASS_NAME "Metag DAG->DAG Pattern Instruction Selection"

namespace {
class MetagDAGToDAGISel : public SelectionDAGISel {
public:
  MetagDAGToDAGISel() = delete;

  MetagDAGToDAGISel(MetagTargetMachine &TM, CodeGenOptLevel OptLevel)
      : SelectionDAGISel(TM, OptLevel) {}

private:
// Include the pieces generated from the target description.
#include "MetagGenDAGISel.inc"

  void Select(SDNode *N) override;

  // A memory operand of inline assembly is its address in a register.
  bool SelectInlineAsmMemoryOperand(const SDValue &Op,
                                    InlineAsm::ConstraintCode ConstraintID,
                                    std::vector<SDValue> &OutOps) override {
    if (ConstraintID != InlineAsm::ConstraintCode::m)
      return true;
    OutOps.push_back(Op);
    return false;
  }

  bool selectPostIncLoad(SDNode *N);
  bool selectAddr(SDValue Addr, SDValue &Base, SDValue &Offset, int64_t Scale);
  bool selectAddrD(SDValue Addr, SDValue &Base, SDValue &Offset) {
    return selectAddr(Addr, Base, Offset, 4);
  }
  bool selectAddrW(SDValue Addr, SDValue &Base, SDValue &Offset) {
    return selectAddr(Addr, Base, Offset, 2);
  }
  bool selectAddrB(SDValue Addr, SDValue &Base, SDValue &Offset) {
    return selectAddr(Addr, Base, Offset, 1);
  }
};

class MetagDAGToDAGISelLegacy : public SelectionDAGISelLegacy {
public:
  static char ID;
  MetagDAGToDAGISelLegacy(MetagTargetMachine &TM, CodeGenOptLevel OptLevel)
      : SelectionDAGISelLegacy(
            ID, std::make_unique<MetagDAGToDAGISel>(TM, OptLevel)) {}
};
} // end anonymous namespace

char MetagDAGToDAGISelLegacy::ID;

INITIALIZE_PASS(MetagDAGToDAGISelLegacy, DEBUG_TYPE, PASS_NAME, false, false)

FunctionPass *llvm::createMetagISelDag(MetagTargetMachine &TM,
                                       CodeGenOptLevel OptLevel) {
  return new MetagDAGToDAGISelLegacy(TM, OptLevel);
}

// Match base + constant offset.  The offset field is 6 bits scaled by the
// access size for a general base register, and 12 bits for the stack
// pointer.  A stack object keeps its frame index; its real offset is checked
// when the frame is laid out.
bool MetagDAGToDAGISel::selectAddr(SDValue Addr, SDValue &Base,
                                   SDValue &Offset, int64_t Scale) {
  SDLoc DL(Addr);

  if (auto *FI = dyn_cast<FrameIndexSDNode>(Addr)) {
    Base = CurDAG->getTargetFrameIndex(FI->getIndex(), MVT::i32);
    Offset = CurDAG->getTargetConstant(0, DL, MVT::i32);
    return true;
  }

  if (CurDAG->isBaseWithConstantOffset(Addr)) {
    int64_t C = cast<ConstantSDNode>(Addr.getOperand(1))->getSExtValue();
    SDValue LHS = Addr.getOperand(0);

    if (auto *FI = dyn_cast<FrameIndexSDNode>(LHS)) {
      Base = CurDAG->getTargetFrameIndex(FI->getIndex(), MVT::i32);
      Offset = CurDAG->getSignedTargetConstant(C, DL, MVT::i32);
      return true;
    }

    bool IsSP = LHS.getOpcode() == ISD::CopyFromReg &&
                cast<RegisterSDNode>(LHS.getOperand(1))->getReg() ==
                    Metag::A0StP;
    int64_t Limit = (IsSP ? 2048 : 32) * Scale;
    if (C % Scale == 0 && C >= -Limit && C < Limit) {
      Base = IsSP ? CurDAG->getRegister(Metag::A0StP, MVT::i32) : LHS;
      Offset = CurDAG->getSignedTargetConstant(C, DL, MVT::i32);
      return true;
    }
  }

  Base = Addr;
  Offset = CurDAG->getTargetConstant(0, DL, MVT::i32);
  return true;
}

// A load that moves its base register on (GETxpi); a sign-extending one
// adds XSDx.  Which loads may do this is decided in
// MetagTargetLowering::getPostIndexedAddressParts.
bool MetagDAGToDAGISel::selectPostIncLoad(SDNode *N) {
  auto *LD = cast<LoadSDNode>(N);
  if (LD->getAddressingMode() != ISD::POST_INC)
    return false;
  unsigned Opc, Ext = 0;
  EVT MemVT = LD->getMemoryVT();
  bool Sext = LD->getExtensionType() == ISD::SEXTLOAD;
  if (MemVT == MVT::i32) {
    Opc = Metag::GETDpi;
  } else if (MemVT == MVT::i16) {
    Opc = Metag::GETWpi;
    Ext = Sext ? Metag::XSDW : 0;
  } else if (MemVT == MVT::i8) {
    Opc = Metag::GETBpi;
    Ext = Sext ? Metag::XSDB : 0;
  } else {
    return false;
  }
  SDLoc DL(N);
  int64_t Inc = cast<ConstantSDNode>(LD->getOffset())->getSExtValue();
  MachineSDNode *MN = CurDAG->getMachineNode(
      Opc, DL, MVT::i32, MVT::i32, MVT::Other, LD->getBasePtr(),
      CurDAG->getSignedTargetConstant(Inc, DL, MVT::i32), LD->getChain());
  CurDAG->setNodeMemRefs(MN, {LD->getMemOperand()});
  SDValue Val(MN, 0);
  if (Ext)
    Val = SDValue(CurDAG->getMachineNode(Ext, DL, MVT::i32, Val), 0);
  ReplaceUses(SDValue(N, 0), Val);
  ReplaceUses(SDValue(N, 1), SDValue(MN, 1));
  ReplaceUses(SDValue(N, 2), SDValue(MN, 2));
  CurDAG->RemoveDeadNode(N);
  return true;
}

void MetagDAGToDAGISel::Select(SDNode *Node) {
  SDLoc DL(Node);

  if (Node->isMachineOpcode()) {
    LLVM_DEBUG(errs() << "== "; Node->dump(CurDAG); errs() << "\n");
    Node->setNodeId(-1);
    return;
  }

  switch (Node->getOpcode()) {
  default:
    break;
  case ISD::LOAD:
    if (selectPostIncLoad(Node))
      return;
    break;
  case ISD::FrameIndex: {
    // The address of a stack object.
    int FI = cast<FrameIndexSDNode>(Node)->getIndex();
    SDValue TFI = CurDAG->getTargetFrameIndex(FI, MVT::i32);
    SDValue Zero = CurDAG->getTargetConstant(0, DL, MVT::i32);
    if (Node->hasOneUse()) {
      CurDAG->SelectNodeTo(Node, Metag::LEAFI, MVT::i32, TFI, Zero);
      return;
    }
    ReplaceNode(Node,
                CurDAG->getMachineNode(Metag::LEAFI, DL, MVT::i32, TFI, Zero));
    return;
  }
  }

  SelectCode(Node);
}
