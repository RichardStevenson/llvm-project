//===-- MetagISelLowering.cpp - Metag DAG lowering ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// Calling convention (the one the vendor's GCC uses):
//
//  * Arguments take 32-bit slots.  Slots 0..5 are the registers D1Ar1,
//    D0Ar2, D1Ar3, D0Ar4, D1Ar5, D0Ar6.  Slot k >= 6 is the word at
//    A0StP - 4*(k-5) at the call, so later slots lie at lower addresses.
//  * A 64-bit argument starts at an even slot and its high word takes the
//    first slot of the pair, the low word the second.
//  * Results come back in D0Re0 (low word) and D1Re0 (high word).
//  * The callee widens narrow integer arguments and results; a caller
//    passes whatever is in the register.
//  * D0.5-D0.7, D1.5-D1.7 are preserved by a callee; the return address is
//    in D1RtP.
//
// Every value this backend computes is in a D0 register.  A value that the
// convention places in a D1 register is moved there, or from there, by a
// copy next to the call or return.
//
//===----------------------------------------------------------------------===//

#include "MetagISelLowering.h"
#include "MCTargetDesc/MetagMCTargetDesc.h"
#include "MetagMachineFunctionInfo.h"
#include "MetagSelectionDAGInfo.h"
#include "MetagSubtarget.h"
#include "llvm/CodeGen/MachineFrameInfo.h"
#include "llvm/CodeGen/MachineFunction.h"
#include "llvm/CodeGen/MachineInstrBuilder.h"
#include "llvm/CodeGen/MachineRegisterInfo.h"
#include "llvm/CodeGen/SelectionDAG.h"
#include "llvm/CodeGen/TargetLoweringObjectFileImpl.h"
#include "llvm/CodeGen/ValueTypes.h"
#include "llvm/IR/Function.h"
#include "llvm/IR/Intrinsics.h"
#include "llvm/Support/ErrorHandling.h"
#include <climits>

using namespace llvm;

#define DEBUG_TYPE "metag-lower"

MetagTargetLowering::MetagTargetLowering(const TargetMachine &TM,
                                         const MetagSubtarget &STI)
    : TargetLowering(TM, STI) {
  addRegisterClass(MVT::i32, &Metag::DRRegClass);
  // GETL and SETL results: a D0/D1 pair (the scheduler weighs its pressure).
  addRegisterClass(MVT::Untyped, &Metag::DPairRegClass);
  computeRegisterProperties(STI.getRegisterInfo());

  setStackPointerRegisterToSaveRestore(Metag::A0StP);
  setBooleanContents(ZeroOrOneBooleanContent);
  setBooleanVectorContents(ZeroOrOneBooleanContent);

  for (MVT VT : MVT::integer_valuetypes()) {
    setLoadExtAction(ISD::EXTLOAD, VT, MVT::i1, Promote);
    setLoadExtAction(ISD::ZEXTLOAD, VT, MVT::i1, Promote);
    setLoadExtAction(ISD::SEXTLOAD, VT, MVT::i1, Promote);
  }
  setOperationAction(ISD::SIGN_EXTEND_INREG, MVT::i1, Expand);

  // Symbol addresses take a MOVT/ADD pair.
  setOperationAction({ISD::GlobalAddress, ISD::ExternalSymbol,
                      ISD::BlockAddress, ISD::JumpTable, ISD::ConstantPool},
                     MVT::i32, Custom);

  // A comparison sets the flags and a branch reads them; there is no
  // instruction that yields a truth value, so SETCC and SELECT go through
  // SELECT_CC, which becomes a branch around a copy.
  setOperationAction(ISD::BR_CC, MVT::i32, Custom);
  setOperationAction(ISD::BRCOND, MVT::Other, Expand);
  setOperationAction(ISD::BR_JT, MVT::Other, Expand);
  setOperationAction(ISD::SELECT_CC, MVT::i32, Custom);
  setOperationAction(ISD::SELECT, MVT::i32, Expand);
  setOperationAction(ISD::SETCC, MVT::i32, Expand);

  // MULD gives the low 32 bits of a product.  This core has no high-half
  // multiply and no divide.
  setOperationAction(
      {ISD::MULHU, ISD::MULHS, ISD::UMUL_LOHI, ISD::SMUL_LOHI}, MVT::i32,
      Expand);
  setOperationAction({ISD::SDIV, ISD::UDIV, ISD::SREM, ISD::UREM}, MVT::i32,
                     LibCall);
  setOperationAction({ISD::SDIVREM, ISD::UDIVREM}, MVT::i32, Expand);

  // A 64-bit addition or subtraction is ADDS/SUBS on the low words and an
  // operation that adds the carry on the high words (ReplaceNodeResults);
  // the generic carry nodes are not used.
  setOperationAction({ISD::ADD, ISD::SUB}, MVT::i64, Custom);
  setOperationAction({ISD::ADDC, ISD::ADDE, ISD::SUBC, ISD::SUBE,
                      ISD::UADDO_CARRY, ISD::USUBO_CARRY, ISD::UADDO,
                      ISD::USUBO, ISD::SADDO, ISD::SSUBO},
                     MVT::i32, Expand);
  setOperationAction({ISD::SHL_PARTS, ISD::SRA_PARTS, ISD::SRL_PARTS},
                     MVT::i32, Expand);

  // A 64-bit load or store of an aligned word is one GETL or SETL (see
  // ReplaceNodeResults and lowerSTORE); others are split into two words.
  setOperationAction({ISD::LOAD, ISD::STORE}, MVT::i64, Custom);

  setOperationAction({ISD::SMIN, ISD::SMAX, ISD::ABS}, MVT::i32, Legal);
  setOperationAction(
      {ISD::ROTL, ISD::ROTR, ISD::BSWAP, ISD::CTLZ, ISD::CTTZ, ISD::CTPOP},
      MVT::i32, Expand);

  // The argument list runs downwards, so va_arg cannot use the generic
  // expansion.  Not supported: variable-sized stack objects.
  setOperationAction(ISD::VASTART, MVT::Other, Custom);
  // (The legaliser looks va_arg up by MVT::Other, the type legaliser by the
  // type of the value.)
  setOperationAction(ISD::VAARG, {MVT::Other, MVT::i64}, Custom);
  setOperationAction({ISD::VACOPY, ISD::VAEND}, MVT::Other, Expand);
  setOperationAction({ISD::STACKSAVE, ISD::STACKRESTORE}, MVT::Other, Expand);
  setOperationAction(ISD::DYNAMIC_STACKALLOC, MVT::i32, Custom);
  // __builtin_setjmp and __builtin_longjmp.  Custom rather than Legal (the
  // legaliser would take Legal for Expand); LowerOperation keeps them.
  setOperationAction(ISD::EH_SJLJ_SETJMP, MVT::i32, Custom);
  setOperationAction(ISD::EH_SJLJ_LONGJMP, MVT::Other, Custom);

  // Keep the source order within a block.  The default (ILP) order moved
  // the conditional ORs of a Viterbi step (flags read straight after their
  // CMP) after the MAXes that use the same sums, so that the sums of
  // several butterflies were live at once and spilled.
  setSchedulingPreference(Sched::Source);

  setMinFunctionAlignment(Align(4));
  setPrefFunctionAlignment(Align(4));
  // A dense switch becomes a table of block addresses in read-only data:
  // range check, load of the entry from table + index (BR_JT is expanded
  // into that load and MOV PC), at the generic size and density limits.
  setMaxAtomicSizeInBitsSupported(0);

  // Loads and stores that move the base register on after the access.
  for (MVT VT : {MVT::i8, MVT::i16, MVT::i32}) {
    setIndexedLoadAction(ISD::POST_INC, VT, Legal);
    setIndexedStoreAction(ISD::POST_INC, VT, Legal);
  }

  // The hardware loop's intrinsics, before they are legalised.
  setTargetDAGCombine({ISD::BRCOND, ISD::BR_CC, ISD::INTRINSIC_VOID});
}

bool MetagTargetLowering::getPostIndexedAddressParts(
    SDNode *N, SDNode *Op, SDValue &Base, SDValue &Offset,
    ISD::MemIndexedMode &AM, SelectionDAG &DAG) const {
  EVT VT;
  if (auto *LD = dyn_cast<LoadSDNode>(N))
    VT = LD->getMemoryVT();
  else if (auto *ST = dyn_cast<StoreSDNode>(N))
    VT = ST->getMemoryVT();
  else
    return false;
  if (VT != MVT::i8 && VT != MVT::i16 && VT != MVT::i32)
    return false;
  if (Op->getOpcode() != ISD::ADD)
    return false;
  auto *C = dyn_cast<ConstantSDNode>(Op->getOperand(1));
  if (!C)
    return false;
  int64_t Size = VT.getStoreSize(), V = C->getSExtValue();
  if (V == 0 || V % Size != 0 || V < -32 * Size || V >= 32 * Size)
    return false;
  Base = Op->getOperand(0);
  Offset = DAG.getSignedConstant(V, SDLoc(N), MVT::i32);
  AM = ISD::POST_INC;
  return true;
}

//===----------------------------------------------------------------------===//
// Hardware loop
//===----------------------------------------------------------------------===//

// The HardwareLoops pass sets the number of turns in the preheader
// (set.loop.iterations) and branches on loop.decrement at the exit.  The
// first becomes a write of TXRPT with one less (BR counts the turns after
// the current one), the second BR, which tests and counts down in one.
static bool isLoopDecrement(SDValue V) {
  return V.getOpcode() == ISD::INTRINSIC_W_CHAIN &&
         V.getConstantOperandVal(1) == Intrinsic::loop_decrement;
}

// Cond, or Cond compared with 0 or 1 or inverted, any number of times: the
// decrement under it, with Done toggled for each inversion.
static SDValue peelLoopDecrement(SDValue Cond, bool &Done) {
  for (;;) {
    if (isLoopDecrement(Cond))
      return Cond;
    if (Cond.getOpcode() == ISD::XOR && isOneConstant(Cond.getOperand(1))) {
      Done = !Done;
      Cond = Cond.getOperand(0);
      continue;
    }
    if (Cond.getOpcode() == ISD::SETCC) {
      ISD::CondCode CC = cast<CondCodeSDNode>(Cond.getOperand(2))->get();
      SDValue RHS = Cond.getOperand(1);
      if ((CC != ISD::SETEQ && CC != ISD::SETNE) ||
          (!isNullConstant(RHS) && !isOneConstant(RHS)))
        return SDValue();
      // (eq x, 0) and (ne x, 1) are "not x".
      if ((CC == ISD::SETEQ) == isNullConstant(RHS))
        Done = !Done;
      Cond = Cond.getOperand(0);
      continue;
    }
    return SDValue();
  }
}

// A branch to Dest when the loop goes on (or, Done, when it has ended).
static SDValue emitLoopBranch(SDValue Chain, SDValue Dec, bool Done,
                              SDValue Dest, const SDLoc &DL,
                              SelectionDAG &DAG) {
  // The intrinsic itself is not selected: its chain goes to its users.
  DAG.ReplaceAllUsesOfValueWith(Dec.getValue(1), Dec.getOperand(0));
  if (Chain == Dec.getValue(1))
    Chain = Dec.getOperand(0);
  return DAG.getNode(Done ? MetagISD::BRRPTZ : MetagISD::BRRPT, DL,
                     MVT::Other, Chain, Dest);
}

SDValue MetagTargetLowering::PerformDAGCombine(SDNode *N,
                                               DAGCombinerInfo &DCI) const {
  SelectionDAG &DAG = DCI.DAG;
  SDLoc DL(N);
  switch (N->getOpcode()) {
  default:
    break;
  case ISD::INTRINSIC_VOID: {
    if (N->getConstantOperandVal(1) != Intrinsic::set_loop_iterations ||
        N->getOperand(2).getValueType() != MVT::i32)
      break;
    SDValue Turns = DAG.getNode(ISD::ADD, DL, MVT::i32, N->getOperand(2),
                                DAG.getAllOnesConstant(DL, MVT::i32));
    return DAG.getNode(MetagISD::SETRPT, DL, MVT::Other, N->getOperand(0),
                       Turns);
  }
  case ISD::BRCOND: {
    bool Done = false;
    SDValue Dec = peelLoopDecrement(N->getOperand(1), Done);
    if (!Dec)
      break;
    return emitLoopBranch(N->getOperand(0), Dec, Done, N->getOperand(2), DL,
                          DAG);
  }
  case ISD::BR_CC: {
    ISD::CondCode CC = cast<CondCodeSDNode>(N->getOperand(1))->get();
    SDValue RHS = N->getOperand(3);
    if ((CC != ISD::SETEQ && CC != ISD::SETNE) ||
        (!isNullConstant(RHS) && !isOneConstant(RHS)))
      break;
    // (eq x, 0) and (ne x, 1) branch when the loop is done.
    bool Done = (CC == ISD::SETEQ) == isNullConstant(RHS);
    SDValue Dec = peelLoopDecrement(N->getOperand(2), Done);
    if (!Dec)
      break;
    return emitLoopBranch(N->getOperand(0), Dec, Done, N->getOperand(4), DL,
                          DAG);
  }
  }
  return SDValue();
}

SDValue MetagTargetLowering::LowerOperation(SDValue Op,
                                            SelectionDAG &DAG) const {
  switch (Op.getOpcode()) {
  case ISD::GlobalAddress:
  case ISD::ExternalSymbol:
  case ISD::BlockAddress:
  case ISD::JumpTable:
  case ISD::ConstantPool:
    return lowerAddress(Op, DAG);
  case ISD::BR_CC:
    return lowerBR_CC(Op, DAG);
  case ISD::SELECT_CC:
    return lowerSELECT_CC(Op, DAG);
  case ISD::VASTART:
    return lowerVASTART(Op, DAG);
  case ISD::VAARG: {
    SDValue Chain;
    SDValue Val = lowerVAARG(Op.getNode(), Chain, DAG);
    return DAG.getMergeValues({Val, Chain}, SDLoc(Op));
  }
  case ISD::DYNAMIC_STACKALLOC:
    return lowerDYNAMIC_STACKALLOC(Op, DAG);
  case ISD::RETURNADDR:
    return lowerRETURNADDR(Op, DAG);
  case ISD::FRAMEADDR:
    return lowerFRAMEADDR(Op, DAG);
  case ISD::EH_SJLJ_SETJMP:
    // Selected as it is (SJLJ_SETJMP); the function needs a frame pointer.
    DAG.getMachineFunction()
        .getInfo<MetagMachineFunctionInfo>()
        ->setCallsSjLjSetjmp(true);
    return Op;
  case ISD::EH_SJLJ_LONGJMP:
    return Op;
  case ISD::STORE:
    return lowerSTORE(Op, DAG);
  default:
    llvm_unreachable("unexpected operation to lower");
  }
}

// A plain 64-bit load or store of an 8-byte aligned word: GETL or SETL moves
// it to or from a D0/D1 pair at once.
static bool isPairAccess(const LSBaseSDNode *N) {
  if (N->getMemoryVT() != MVT::i64 || !N->isUnindexed() || N->isAtomic() ||
      N->getAlign() < Align(8))
    return false;
  if (auto *LD = dyn_cast<LoadSDNode>(N))
    return LD->getExtensionType() == ISD::NON_EXTLOAD;
  return !cast<StoreSDNode>(N)->isTruncatingStore();
}

SDValue MetagTargetLowering::lowerSTORE(SDValue Op, SelectionDAG &DAG) const {
  auto *ST = cast<StoreSDNode>(Op);
  if (!isPairAccess(ST))
    return SDValue(); // the generic split into two words
  SDLoc DL(Op);
  auto [Lo, Hi] = DAG.SplitScalar(ST->getValue(), DL, MVT::i32, MVT::i32);
  return DAG.getMemIntrinsicNode(MetagISD::SETL, DL, DAG.getVTList(MVT::Other),
                                 {ST->getChain(), Lo, Hi, ST->getBasePtr()},
                                 MVT::i64, ST->getMemOperand());
}

void MetagTargetLowering::ReplaceNodeResults(SDNode *N,
                                             SmallVectorImpl<SDValue> &Results,
                                             SelectionDAG &DAG) const {
  if (N->getOpcode() == ISD::ADD || N->getOpcode() == ISD::SUB) {
    assert(N->getValueType(0) == MVT::i64 && "unexpected type to replace");
    bool Add = N->getOpcode() == ISD::ADD;
    SDLoc DL(N);
    auto [AL, AH] = DAG.SplitScalar(N->getOperand(0), DL, MVT::i32, MVT::i32);
    auto [BL, BH] = DAG.SplitScalar(N->getOperand(1), DL, MVT::i32, MVT::i32);
    SDValue Lo = DAG.getNode(Add ? MetagISD::ADDS : MetagISD::SUBS, DL,
                             DAG.getVTList(MVT::i32, MVT::Glue), AL, BL);
    SDValue Hi = DAG.getNode(Add ? MetagISD::ADDX : MetagISD::SUBX, DL,
                             MVT::i32, AH, BH, Lo.getValue(1));
    Results.push_back(DAG.getNode(ISD::BUILD_PAIR, DL, MVT::i64, Lo, Hi));
    return;
  }
  if (N->getOpcode() == ISD::LOAD) {
    auto *LD = cast<LoadSDNode>(N);
    if (!isPairAccess(LD))
      return; // the generic split into two words
    SDLoc DL(N);
    SDValue L = DAG.getMemIntrinsicNode(
        MetagISD::GETL, DL, DAG.getVTList(MVT::i32, MVT::i32, MVT::Other),
        {LD->getChain(), LD->getBasePtr()}, MVT::i64, LD->getMemOperand());
    Results.push_back(DAG.getNode(ISD::BUILD_PAIR, DL, MVT::i64,
                                  L.getValue(0), L.getValue(1)));
    Results.push_back(L.getValue(2));
    return;
  }
  if (N->getOpcode() != ISD::VAARG)
    return;
  SDValue Chain;
  Results.push_back(lowerVAARG(N, Chain, DAG));
  Results.push_back(Chain);
}

SDValue MetagTargetLowering::lowerAddress(SDValue Op, SelectionDAG &DAG) const {
  SDLoc DL(Op);
  SDValue Target;
  if (const auto *N = dyn_cast<GlobalAddressSDNode>(Op))
    Target = DAG.getTargetGlobalAddress(N->getGlobal(), DL, MVT::i32,
                                        N->getOffset());
  else if (const auto *N = dyn_cast<ExternalSymbolSDNode>(Op))
    Target = DAG.getTargetExternalSymbol(N->getSymbol(), MVT::i32);
  else if (const auto *N = dyn_cast<BlockAddressSDNode>(Op))
    Target = DAG.getTargetBlockAddress(N->getBlockAddress(), MVT::i32,
                                       N->getOffset());
  else if (const auto *N = dyn_cast<JumpTableSDNode>(Op))
    Target = DAG.getTargetJumpTable(N->getIndex(), MVT::i32);
  else if (const auto *N = dyn_cast<ConstantPoolSDNode>(Op))
    Target = DAG.getTargetConstantPool(N->getConstVal(), MVT::i32,
                                       N->getAlign(), N->getOffset());
  else
    llvm_unreachable("unexpected address node");
  return DAG.getNode(MetagISD::Wrapper, DL, MVT::i32, Target);
}

//===----------------------------------------------------------------------===//
// Comparisons
//===----------------------------------------------------------------------===//

static MetagCC::CondCode toMetagCC(ISD::CondCode CC) {
  switch (CC) {
  default:
    llvm_unreachable("unexpected integer condition");
  case ISD::SETEQ:
    return MetagCC::EQ;
  case ISD::SETNE:
    return MetagCC::NE;
  case ISD::SETLT:
    return MetagCC::LT;
  case ISD::SETGE:
    return MetagCC::GE;
  case ISD::SETGT:
    return MetagCC::GT;
  case ISD::SETLE:
    return MetagCC::LE;
  case ISD::SETULT:
    return MetagCC::LO;
  case ISD::SETUGE:
    return MetagCC::HS;
  case ISD::SETUGT:
    return MetagCC::HI;
  case ISD::SETULE:
    return MetagCC::LS;
  }
}

// Emit CMP and return its flags as glue; TargetCC receives the condition a
// branch should test.
static SDValue emitCmp(SDValue LHS, SDValue RHS, ISD::CondCode CC,
                       SDValue &TargetCC, const SDLoc &DL, SelectionDAG &DAG) {
  TargetCC = DAG.getConstant(toMetagCC(CC), DL, MVT::i32);
  return DAG.getNode(MetagISD::CMP, DL, MVT::Glue, LHS, RHS);
}

SDValue MetagTargetLowering::lowerBR_CC(SDValue Op, SelectionDAG &DAG) const {
  SDValue Chain = Op.getOperand(0);
  ISD::CondCode CC = cast<CondCodeSDNode>(Op.getOperand(1))->get();
  SDValue LHS = Op.getOperand(2);
  SDValue RHS = Op.getOperand(3);
  SDValue Dest = Op.getOperand(4);
  SDLoc DL(Op);

  SDValue TargetCC;
  SDValue Flags = emitCmp(LHS, RHS, CC, TargetCC, DL, DAG);
  return DAG.getNode(MetagISD::BR_CC, DL, Op.getValueType(), Chain, Dest,
                     TargetCC, Flags);
}

SDValue MetagTargetLowering::lowerSELECT_CC(SDValue Op,
                                            SelectionDAG &DAG) const {
  SDValue LHS = Op.getOperand(0);
  SDValue RHS = Op.getOperand(1);
  SDValue TrueV = Op.getOperand(2);
  SDValue FalseV = Op.getOperand(3);
  ISD::CondCode CC = cast<CondCodeSDNode>(Op.getOperand(4))->get();
  SDLoc DL(Op);

  SDValue TargetCC;
  SDValue Flags = emitCmp(LHS, RHS, CC, TargetCC, DL, DAG);
  return DAG.getNode(MetagISD::SELECT_CC, DL, Op.getValueType(), TrueV, FalseV,
                     TargetCC, Flags);
}

// SELECT becomes a conditional branch around a copy:
//
//   thisMBB:  ...
//             Bcc sinkMBB
//   copyMBB:  (falls through)
//   sinkMBB:  dst = phi [t, thisMBB], [f, copyMBB]
//
// COPYW (dst, src, n words, n at least one) becomes a loop of word loads and
// stores with post-increment, counted down in a register:
//
//   thisMBB:  ...
//   loopMBB:  d = phi [dst, thisMBB], [d2, loopMBB]   (also s and c)
//             v, s2 = GETD [s+#4++]
//             d2 = SETD [d+#4++], v
//             c2 = SUBS c, #1
//             BNE loopMBB
//   exitMBB:  ...
// It does not use the hardware loop: TXRPT may be counting a loop around
// the call.
static MachineBasicBlock *emitCopyWords(MachineInstr &MI,
                                        MachineBasicBlock *BB) {
  MachineFunction *F = BB->getParent();
  const TargetInstrInfo &TII = *F->getSubtarget().getInstrInfo();
  MachineRegisterInfo &MRI = F->getRegInfo();
  DebugLoc DL = MI.getDebugLoc();
  const TargetRegisterClass *RC = &Metag::DRRegClass;

  const BasicBlock *LLVMBB = BB->getBasicBlock();
  MachineFunction::iterator It = ++BB->getIterator();
  MachineBasicBlock *LoopMBB = F->CreateMachineBasicBlock(LLVMBB);
  MachineBasicBlock *ExitMBB = F->CreateMachineBasicBlock(LLVMBB);
  F->insert(It, LoopMBB);
  F->insert(It, ExitMBB);

  ExitMBB->splice(ExitMBB->begin(), BB,
                  std::next(MachineBasicBlock::iterator(MI)), BB->end());
  ExitMBB->transferSuccessorsAndUpdatePHIs(BB);
  BB->addSuccessor(LoopMBB);
  LoopMBB->addSuccessor(LoopMBB);
  LoopMBB->addSuccessor(ExitMBB);

  Register D = MRI.createVirtualRegister(RC);
  Register D2 = MRI.createVirtualRegister(RC);
  Register S = MRI.createVirtualRegister(RC);
  Register S2 = MRI.createVirtualRegister(RC);
  Register C = MRI.createVirtualRegister(RC);
  Register C2 = MRI.createVirtualRegister(RC);
  Register V = MRI.createVirtualRegister(RC);

  BuildMI(LoopMBB, DL, TII.get(Metag::PHI), D)
      .addReg(MI.getOperand(0).getReg())
      .addMBB(BB)
      .addReg(D2)
      .addMBB(LoopMBB);
  BuildMI(LoopMBB, DL, TII.get(Metag::PHI), S)
      .addReg(MI.getOperand(1).getReg())
      .addMBB(BB)
      .addReg(S2)
      .addMBB(LoopMBB);
  BuildMI(LoopMBB, DL, TII.get(Metag::PHI), C)
      .addReg(MI.getOperand(2).getReg())
      .addMBB(BB)
      .addReg(C2)
      .addMBB(LoopMBB);
  BuildMI(LoopMBB, DL, TII.get(Metag::GETDpi), V)
      .addReg(S2, RegState::Define)
      .addReg(S)
      .addImm(4);
  BuildMI(LoopMBB, DL, TII.get(Metag::SETDpi), D2)
      .addReg(V)
      .addReg(D)
      .addImm(4);
  BuildMI(LoopMBB, DL, TII.get(Metag::SUBriS), C2).addReg(C).addImm(1);
  BuildMI(LoopMBB, DL, TII.get(Metag::Bcc))
      .addMBB(LoopMBB)
      .addImm(MetagCC::NE);

  MI.eraseFromParent();
  return ExitMBB;
}

// __builtin_setjmp and __builtin_longjmp (llvm.eh.sjlj.setjmp/longjmp).
// The buffer holds words: [0] the frame address (A0FrP; stored by the front
// end), [1] the address to resume at (stored here), [2] the stack pointer
// (stored by the front end).  A function that calls setjmp always has a
// frame pointer (see MetagFrameLowering::hasFPImpl), so its frame is
// addressed from A0FrP and the resume block needs nothing else.
//
//   thisMBB:    buf[1] = restoreMBB
//               SJLJ_SETUP restoreMBB  (clobbers every register)
//   mainMBB:    v0 = 0                 (falls through)
//   sinkMBB:    v = phi(v0, v1)
//   restoreMBB: v1 = 1; B sinkMBB      (reached by longjmp)
static MachineBasicBlock *emitSjLjSetJmp(MachineInstr &MI,
                                         MachineBasicBlock *MBB) {
  MachineFunction *MF = MBB->getParent();
  const TargetInstrInfo &TII = *MF->getSubtarget().getInstrInfo();
  const TargetRegisterInfo &TRI = *MF->getSubtarget().getRegisterInfo();
  MachineRegisterInfo &MRI = MF->getRegInfo();
  DebugLoc DL = MI.getDebugLoc();
  const TargetRegisterClass *RC = &Metag::DRRegClass;

  const BasicBlock *LLVMBB = MBB->getBasicBlock();
  MachineFunction::iterator It = ++MBB->getIterator();
  MachineBasicBlock *MainMBB = MF->CreateMachineBasicBlock(LLVMBB);
  MachineBasicBlock *SinkMBB = MF->CreateMachineBasicBlock(LLVMBB);
  MachineBasicBlock *RestoreMBB = MF->CreateMachineBasicBlock(LLVMBB);
  MF->insert(It, MainMBB);
  MF->insert(It, SinkMBB);
  MF->push_back(RestoreMBB);
  RestoreMBB->setMachineBlockAddressTaken();

  SinkMBB->splice(SinkMBB->begin(), MBB,
                  std::next(MachineBasicBlock::iterator(MI)), MBB->end());
  SinkMBB->transferSuccessorsAndUpdatePHIs(MBB);

  Register Dst = MI.getOperand(0).getReg();
  Register Buf = MI.getOperand(1).getReg();
  Register Hi = MRI.createVirtualRegister(RC);
  Register Label = MRI.createVirtualRegister(RC);
  Register MainDst = MRI.createVirtualRegister(RC);
  Register RestoreDst = MRI.createVirtualRegister(RC);

  BuildMI(*MBB, MI, DL, TII.get(Metag::MOVThi), Hi).addMBB(RestoreMBB);
  BuildMI(*MBB, MI, DL, TII.get(Metag::ADDlo), Label)
      .addReg(Hi)
      .addMBB(RestoreMBB);
  BuildMI(*MBB, MI, DL, TII.get(Metag::SETD))
      .addReg(Label)
      .addReg(Buf)
      .addImm(4);
  // Nothing survives a longjmp in a register: values live across this point
  // go to the frame, and the function saves every callee-saved register.
  BuildMI(*MBB, MI, DL, TII.get(Metag::SJLJ_SETUP))
      .addMBB(RestoreMBB)
      .addRegMask(TRI.getNoPreservedMask());
  MBB->addSuccessor(MainMBB);
  MBB->addSuccessor(RestoreMBB);

  BuildMI(MainMBB, DL, TII.get(Metag::MOVri), MainDst).addImm(0);
  MainMBB->addSuccessor(SinkMBB);

  BuildMI(RestoreMBB, DL, TII.get(Metag::MOVri), RestoreDst).addImm(1);
  BuildMI(RestoreMBB, DL, TII.get(Metag::B)).addMBB(SinkMBB);
  RestoreMBB->addSuccessor(SinkMBB);

  BuildMI(*SinkMBB, SinkMBB->begin(), DL, TII.get(Metag::PHI), Dst)
      .addReg(MainDst)
      .addMBB(MainMBB)
      .addReg(RestoreDst)
      .addMBB(RestoreMBB);

  MI.eraseFromParent();
  return SinkMBB;
}

// Reloads the frame pointer, the stack pointer and the resume address from
// the buffer and jumps.  All three words are read before A0FrP or A0StP
// changes.
static MachineBasicBlock *emitSjLjLongJmp(MachineInstr &MI,
                                          MachineBasicBlock *MBB) {
  MachineFunction *MF = MBB->getParent();
  const TargetInstrInfo &TII = *MF->getSubtarget().getInstrInfo();
  MachineRegisterInfo &MRI = MF->getRegInfo();
  DebugLoc DL = MI.getDebugLoc();
  const TargetRegisterClass *RC = &Metag::DRRegClass;

  Register Buf = MI.getOperand(0).getReg();
  Register FP = MRI.createVirtualRegister(RC);
  Register Target = MRI.createVirtualRegister(RC);
  Register SP = MRI.createVirtualRegister(RC);
  BuildMI(*MBB, MI, DL, TII.get(Metag::GETD), FP).addReg(Buf).addImm(0);
  BuildMI(*MBB, MI, DL, TII.get(Metag::GETD), Target).addReg(Buf).addImm(4);
  BuildMI(*MBB, MI, DL, TII.get(Metag::GETD), SP).addReg(Buf).addImm(8);
  BuildMI(*MBB, MI, DL, TII.get(Metag::MOVrr), Metag::A0FrP).addReg(FP);
  BuildMI(*MBB, MI, DL, TII.get(Metag::MOVrr), Metag::A0StP).addReg(SP);
  BuildMI(*MBB, MI, DL, TII.get(Metag::BRIND)).addReg(Target);
  MI.eraseFromParent();
  return MBB;
}

MachineBasicBlock *
MetagTargetLowering::EmitInstrWithCustomInserter(MachineInstr &MI,
                                                 MachineBasicBlock *BB) const {
  if (MI.getOpcode() == Metag::COPYW)
    return emitCopyWords(MI, BB);
  if (MI.getOpcode() == Metag::SJLJ_SETJMP)
    return emitSjLjSetJmp(MI, BB);
  if (MI.getOpcode() == Metag::SJLJ_LONGJMP)
    return emitSjLjLongJmp(MI, BB);
  assert(MI.getOpcode() == Metag::SELECT && "unexpected custom inserter");
  const TargetInstrInfo &TII = *BB->getParent()->getSubtarget().getInstrInfo();
  DebugLoc DL = MI.getDebugLoc();

  const BasicBlock *LLVMBB = BB->getBasicBlock();
  MachineFunction::iterator It = ++BB->getIterator();
  MachineFunction *F = BB->getParent();
  MachineBasicBlock *ThisMBB = BB;
  MachineBasicBlock *CopyMBB = F->CreateMachineBasicBlock(LLVMBB);
  MachineBasicBlock *SinkMBB = F->CreateMachineBasicBlock(LLVMBB);
  F->insert(It, CopyMBB);
  F->insert(It, SinkMBB);

  SinkMBB->splice(SinkMBB->begin(), BB,
                  std::next(MachineBasicBlock::iterator(MI)), BB->end());
  SinkMBB->transferSuccessorsAndUpdatePHIs(BB);
  BB->addSuccessor(CopyMBB);
  BB->addSuccessor(SinkMBB);

  BuildMI(BB, DL, TII.get(Metag::Bcc))
      .addMBB(SinkMBB)
      .addImm(MI.getOperand(3).getImm());

  CopyMBB->addSuccessor(SinkMBB);

  BuildMI(*SinkMBB, SinkMBB->begin(), DL, TII.get(Metag::PHI),
          MI.getOperand(0).getReg())
      .addReg(MI.getOperand(2).getReg())
      .addMBB(CopyMBB)
      .addReg(MI.getOperand(1).getReg())
      .addMBB(ThisMBB);

  MI.eraseFromParent();
  return SinkMBB;
}

//===----------------------------------------------------------------------===//
// Calling convention
//===----------------------------------------------------------------------===//

namespace {
// Where one 32-bit piece of an argument goes.
struct ArgLoc {
  MCRegister Reg; // valid for a register slot
  int64_t Offset; // otherwise: offset from A0StP at the call
  // A byval aggregate is one argument for all its slots, First to
  // First + Words - 1; Offset is then where its first word goes (the place
  // of its last slot) and Reg is not valid even if some slots are
  // registers.
  unsigned First = 0;
  unsigned Words = 0;
  bool isReg() const { return Reg.isValid(); }
  bool isByVal() const { return Words != 0; }
};
} // end anonymous namespace

static const MCPhysReg ArgRegs[] = {Metag::D1Ar1, Metag::D0Ar2, Metag::D1Ar3,
                                    Metag::D0Ar4, Metag::D1Ar5, Metag::D0Ar6};
static const unsigned NumArgRegs = std::size(ArgRegs);
static const MCPhysReg RetRegs[] = {Metag::D0Re0, Metag::D1Re0};

// Where a slot lives in memory, as an offset from A0StP at the call: the
// seventh slot is the word just below it, and the slots go on downwards.
// The six register slots continue the same run upwards, which is where a
// variadic function stores them.
static int64_t slotOffset(unsigned Slot) {
  return -4 * ((int64_t)Slot - (int64_t)NumArgRegs + 1);
}

static ArgLoc slotLoc(unsigned Slot) {
  ArgLoc L;
  if (Slot < NumArgRegs) {
    L.Reg = ArgRegs[Slot];
    L.Offset = 0;
  } else {
    L.Reg = MCRegister();
    L.Offset = slotOffset(Slot);
  }
  return L;
}

// Assign a slot to every piece of every argument and return the number of
// slots used.  The pieces of one source-level value (a 64-bit integer split
// into low and high words, or an aggregate passed as an array of words)
// arrive in memory order.  A value of one piece takes the next slot.  A
// larger one takes consecutive slots in reverse order and ends on an even
// slot, so that where the slots are on the stack its words lie in memory
// order on an 8-byte boundary.
template <typename ArgT>
static unsigned assignArgSlots(const SmallVectorImpl<ArgT> &Args,
                               SmallVectorImpl<ArgLoc> &Locs) {
  unsigned Slot = 0;
  for (unsigned I = 0, E = Args.size(); I != E;) {
    if (Args[I].Flags.isByVal()) {
      // A large aggregate (see MetagABIInfo) arrives as one pointer but
      // takes the slots its words would: one per word, in reverse order,
      // ending on an even slot.
      unsigned W = std::max<unsigned>(
          1, divideCeil(Args[I].Flags.getByValSize(), 4));
      if (W > 1)
        Slot = alignTo(Slot + W, 2) - W;
      ArgLoc L;
      L.Reg = MCRegister();
      L.Offset = slotOffset(Slot + W - 1);
      L.First = Slot;
      L.Words = W;
      Locs.push_back(L);
      Slot += W;
      ++I;
      continue;
    }
    unsigned N = 1;
    if (Args[I].Flags.isInConsecutiveRegs()) {
      while (I + N < E && !Args[I + N - 1].Flags.isInConsecutiveRegsLast())
        ++N;
    } else if (Args[I].Flags.isSplit()) {
      while (I + N < E && !Args[I + N - 1].Flags.isSplitEnd())
        ++N;
    }
    if (N > 1)
      Slot = alignTo(Slot + N, 2) - N;
    for (unsigned P = 0; P != N; ++P)
      Locs.push_back(slotLoc(Slot + N - 1 - P));
    Slot += N;
    I += N;
  }
  return Slot;
}

// An aggregate passed in the argument slots arrives as an array of words:
// keep its words together so that assignArgSlots sees them as one value.
bool MetagTargetLowering::functionArgumentNeedsConsecutiveRegisters(
    Type *Ty, CallingConv::ID CallConv, bool IsVarArg,
    const DataLayout &DL) const {
  return Ty->isArrayTy();
}

SDValue MetagTargetLowering::LowerFormalArguments(
    SDValue Chain, CallingConv::ID CallConv, bool IsVarArg,
    const SmallVectorImpl<ISD::InputArg> &Ins, const SDLoc &DL,
    SelectionDAG &DAG, SmallVectorImpl<SDValue> &InVals) const {
  MachineFunction &MF = DAG.getMachineFunction();
  MachineFrameInfo &MFI = MF.getFrameInfo();
  auto *FuncInfo = MF.getInfo<MetagMachineFunctionInfo>();

  SmallVector<ArgLoc, 16> Locs;
  unsigned Slots = assignArgSlots(Ins, Locs);

  for (unsigned I = 0, E = Ins.size(); I != E; ++I) {
    if (Locs[I].isByVal()) {
      // Its words lie in memory order from its last slot upwards.  Those
      // that came in registers are stored where their slots would be, above
      // the incoming stack slots (as a variadic function stores its register
      // slots), so that the whole aggregate is one block of memory; the
      // value is its address.
      const ArgLoc &L = Locs[I];
      unsigned End = L.First + L.Words;
      int FI = MFI.CreateFixedObject(4 * (uint64_t)L.Words, L.Offset,
                                     /*IsImmutable=*/false);
      SDValue FIN = DAG.getFrameIndex(FI, MVT::i32);
      SmallVector<SDValue, 6> Stores;
      for (unsigned S = L.First; S < End && S < NumArgRegs; ++S) {
        unsigned Byte = 4 * (End - 1 - S);
        Register VReg = MF.addLiveIn(ArgRegs[S], &Metag::DRRegClass);
        SDValue Word = DAG.getCopyFromReg(Chain, DL, VReg, MVT::i32);
        SDValue Ptr = DAG.getNode(ISD::ADD, DL, MVT::i32, FIN,
                                  DAG.getConstant(Byte, DL, MVT::i32));
        Stores.push_back(DAG.getStore(
            Word.getValue(1), DL, Word, Ptr,
            MachinePointerInfo::getFixedStack(MF, FI, Byte)));
      }
      if (!Stores.empty()) {
        Stores.push_back(Chain);
        Chain = DAG.getNode(ISD::TokenFactor, DL, MVT::Other, Stores);
      }
      InVals.push_back(FIN);
      continue;
    }

    SDValue Val;
    if (Locs[I].isReg()) {
      Register VReg = MF.addLiveIn(Locs[I].Reg, &Metag::DRRegClass);
      Val = DAG.getCopyFromReg(Chain, DL, VReg, MVT::i32);
    } else {
      int FI = MFI.CreateFixedObject(4, Locs[I].Offset, true);
      SDValue FIN = DAG.getFrameIndex(FI, MVT::i32);
      Val = DAG.getLoad(MVT::i32, DL, Chain, FIN,
                        MachinePointerInfo::getFixedStack(MF, FI));
    }

    // The caller does not widen a narrow argument, so do it here.
    const ISD::ArgFlagsTy &Flags = Ins[I].Flags;
    EVT ArgVT = Ins[I].ArgVT;
    if (!Flags.isByVal() && ArgVT.isScalarInteger() &&
        ArgVT.getSizeInBits() < 32) {
      if (Flags.isSExt())
        Val = DAG.getNode(ISD::SIGN_EXTEND_INREG, DL, MVT::i32, Val,
                          DAG.getValueType(ArgVT));
      else if (Flags.isZExt())
        Val = DAG.getZeroExtendInReg(Val, DL, ArgVT);
    }

    // Keep the hidden struct-return pointer: it is also the result.
    if (Flags.isSRet()) {
      Register Reg = MF.getRegInfo().createVirtualRegister(&Metag::DRRegClass);
      FuncInfo->setSRetReturnReg(Reg);
      SDValue Copy = DAG.getCopyToReg(DAG.getEntryNode(), DL, Reg, Val);
      Chain = DAG.getNode(ISD::TokenFactor, DL, MVT::Other, Copy, Chain);
    }

    InVals.push_back(Val);
  }

  // A variadic function stores the unnamed register slots directly above
  // the incoming stack slots.  Every slot is then one word in a single
  // descending run, which is what va_arg walks.
  if (IsVarArg) {
    SmallVector<SDValue, 8> Stores;
    int FirstFI = 0;
    for (unsigned Slot = Slots; Slot < NumArgRegs; ++Slot) {
      int FI = MFI.CreateFixedObject(4, slotOffset(Slot), false);
      if (Slot == Slots)
        FirstFI = FI;
      Register VReg = MF.addLiveIn(ArgRegs[Slot], &Metag::DRRegClass);
      SDValue Val = DAG.getCopyFromReg(Chain, DL, VReg, MVT::i32);
      Stores.push_back(
          DAG.getStore(Val.getValue(1), DL, Val, DAG.getFrameIndex(FI, MVT::i32),
                       MachinePointerInfo::getFixedStack(MF, FI)));
    }
    if (Slots >= NumArgRegs)
      FirstFI = MFI.CreateFixedObject(4, slotOffset(Slots), false);
    FuncInfo->setVarArgsFrameIndex(FirstFI);
    if (!Stores.empty()) {
      Stores.push_back(Chain);
      Chain = DAG.getNode(ISD::TokenFactor, DL, MVT::Other, Stores);
    }
  }

  return Chain;
}

// The return address of this function is what D1RtP held on entry.  Nothing
// links one frame to the next, so an outer frame has no answer: null.
SDValue MetagTargetLowering::lowerRETURNADDR(SDValue Op,
                                             SelectionDAG &DAG) const {
  SDLoc DL(Op);
  if (Op.getConstantOperandVal(0) != 0)
    return DAG.getConstant(0, DL, MVT::i32);
  MachineFunction &MF = DAG.getMachineFunction();
  MF.getFrameInfo().setReturnAddressIsTaken(true);
  Register VReg = MF.addLiveIn(Metag::D1RtP, &Metag::GPRRegClass);
  return DAG.getCopyFromReg(DAG.getEntryNode(), DL, VReg, MVT::i32);
}

// The frame address is the stack pointer on entry: the lowest address of
// the frame, since the stack grows upwards.
SDValue MetagTargetLowering::lowerFRAMEADDR(SDValue Op,
                                            SelectionDAG &DAG) const {
  SDLoc DL(Op);
  if (Op.getConstantOperandVal(0) != 0)
    return DAG.getConstant(0, DL, MVT::i32);
  MachineFunction &MF = DAG.getMachineFunction();
  MF.getFrameInfo().setFrameAddressIsTaken(true);
  int FI = MF.getFrameInfo().CreateFixedObject(4, 0, true);
  return DAG.getFrameIndex(FI, MVT::i32);
}

// alloca and variable-length arrays.  The stack grows up, so the new block
// starts at the present stack pointer and the stack pointer moves up past
// it.  The block is not in use until the stack pointer has moved, so
// nothing is ever live at or above A0StP.  The size arrives already rounded
// up to the stack alignment.
SDValue MetagTargetLowering::lowerDYNAMIC_STACKALLOC(SDValue Op,
                                                     SelectionDAG &DAG) const {
  SDLoc DL(Op);
  SDValue Chain = Op.getOperand(0);
  SDValue Size = Op.getOperand(1);
  MaybeAlign Alignment =
      cast<ConstantSDNode>(Op.getOperand(2))->getMaybeAlignValue();
  Align StackAlign = DAG.getSubtarget().getFrameLowering()->getStackAlign();

  SDValue Block = DAG.getCopyFromReg(Chain, DL, Metag::A0StP, MVT::i32);
  Chain = Block.getValue(1);
  if (Alignment && *Alignment > StackAlign) {
    // An over-aligned block starts at the next such boundary and the stack
    // pointer is rounded up again past its end.
    uint64_t A = Alignment->value();
    Block = DAG.getNode(ISD::ADD, DL, MVT::i32, Block,
                        DAG.getConstant(A - 1, DL, MVT::i32));
    Block = DAG.getNode(ISD::AND, DL, MVT::i32, Block,
                        DAG.getSignedConstant(-(int64_t)A, DL, MVT::i32));
  }
  SDValue Top = DAG.getNode(ISD::ADD, DL, MVT::i32, Block, Size);
  Chain = DAG.getCopyToReg(Chain, DL, Metag::A0StP, Top);
  return DAG.getMergeValues({Block, Chain}, DL);
}

// va_list is one pointer.  It starts one word above the first unnamed slot;
// va_arg steps it down past each argument before reading.
SDValue MetagTargetLowering::lowerVASTART(SDValue Op, SelectionDAG &DAG) const {
  MachineFunction &MF = DAG.getMachineFunction();
  auto *FuncInfo = MF.getInfo<MetagMachineFunctionInfo>();
  SDLoc DL(Op);
  SDValue FI = DAG.getFrameIndex(FuncInfo->getVarArgsFrameIndex(), MVT::i32);
  SDValue Ptr = DAG.getNode(ISD::ADD, DL, MVT::i32, FI,
                            DAG.getConstant(4, DL, MVT::i32));
  const Value *SV = cast<SrcValueSDNode>(Op.getOperand(2))->getValue();
  return DAG.getStore(Op.getOperand(0), DL, Ptr, Op.getOperand(1),
                      MachinePointerInfo(SV));
}

// va_arg as an instruction (Clang expands it itself, see MetagABIInfo).  A
// value of one word is at the list pointer less four; a larger one is at the
// pointer less its size, rounded down to a multiple of eight, with the low
// word first.  The pointer is left at the value.
SDValue MetagTargetLowering::lowerVAARG(SDNode *N, SDValue &Chain,
                                        SelectionDAG &DAG) const {
  SDLoc DL(N);
  EVT VT = N->getValueType(0);
  SDValue ListPtr = N->getOperand(1);
  const Value *SV = cast<SrcValueSDNode>(N->getOperand(2))->getValue();
  unsigned Size = VT.getStoreSize();
  assert((Size == 4 || Size == 8) && "va_arg of an unexpected type");

  SDValue Cur = DAG.getLoad(MVT::i32, DL, N->getOperand(0), ListPtr,
                            MachinePointerInfo(SV));
  SDValue Next = DAG.getNode(ISD::SUB, DL, MVT::i32, Cur,
                             DAG.getConstant(Size, DL, MVT::i32));
  if (Size > 4)
    Next = DAG.getNode(ISD::AND, DL, MVT::i32, Next,
                       DAG.getSignedConstant(-8, DL, MVT::i32));
  SDValue Store = DAG.getStore(Cur.getValue(1), DL, Next, ListPtr,
                               MachinePointerInfo(SV));
  SDValue Lo = DAG.getLoad(MVT::i32, DL, Store, Next, MachinePointerInfo());
  if (Size == 4) {
    Chain = Lo.getValue(1);
    return Lo;
  }
  SDValue HiPtr = DAG.getNode(ISD::ADD, DL, MVT::i32, Next,
                              DAG.getConstant(4, DL, MVT::i32));
  SDValue Hi = DAG.getLoad(MVT::i32, DL, Store, HiPtr, MachinePointerInfo());
  Chain = DAG.getNode(ISD::TokenFactor, DL, MVT::Other, Lo.getValue(1),
                      Hi.getValue(1));
  return DAG.getNode(ISD::BUILD_PAIR, DL, MVT::i64, Lo, Hi);
}

SDValue MetagTargetLowering::LowerCall(TargetLowering::CallLoweringInfo &CLI,
                                       SmallVectorImpl<SDValue> &InVals) const {
  SelectionDAG &DAG = CLI.DAG;
  SDLoc &DL = CLI.DL;
  SmallVectorImpl<ISD::OutputArg> &Outs = CLI.Outs;
  SmallVectorImpl<SDValue> &OutVals = CLI.OutVals;
  SmallVectorImpl<ISD::InputArg> &Ins = CLI.Ins;
  SDValue Chain = CLI.Chain;
  SDValue Callee = CLI.Callee;
  MachineFunction &MF = DAG.getMachineFunction();

  CLI.IsTailCall = false;

  SmallVector<ArgLoc, 16> Locs;
  unsigned Slots = assignArgSlots(Outs, Locs);
  unsigned NumBytes =
      Slots > NumArgRegs ? alignTo((Slots - NumArgRegs) * 4, 8) : 0;

  Chain = DAG.getCALLSEQ_START(Chain, NumBytes, 0, DL);

  SmallVector<std::pair<MCRegister, SDValue>, 6> RegsToPass;
  SmallVector<SDValue, 8> MemOpChains;
  SDValue StackPtr;

  for (unsigned I = 0, E = Outs.size(); I != E; ++I) {
    SDValue Arg = OutVals[I];
    if (Locs[I].isByVal()) {
      // An aggregate passed by value (byval: Clang uses it for one of more
      // than 4096 bytes, see MetagABIInfo) goes into its slots as the array
      // of its words would: word P in slot First + Words - 1 - P.  The
      // words in register slots are loaded; the rest are its first words,
      // copied as a block to the place of its last slot.  The copy is a
      // loop of its own (COPYW), as a call to memcpy cannot sit inside the
      // call sequence.
      const ArgLoc &L = Locs[I];
      Align A = Outs[I].Flags.getNonZeroByValAlign();
      if (A < Align(4))
        reportFatalUsageError(
            "Metag: a byval argument needs an alignment of at least 4");
      unsigned End = L.First + L.Words;
      for (unsigned S = L.First; S < End && S < NumArgRegs; ++S) {
        unsigned Byte = 4 * (End - 1 - S);
        SDValue Ptr = DAG.getNode(ISD::ADD, DL, MVT::i32, Arg,
                                  DAG.getConstant(Byte, DL, MVT::i32));
        SDValue Word = DAG.getLoad(MVT::i32, DL, Chain, Ptr,
                                   MachinePointerInfo(),
                                   commonAlignment(A, Byte));
        MemOpChains.push_back(Word.getValue(1));
        RegsToPass.push_back({ArgRegs[S], Word});
      }
      if (End > NumArgRegs) {
        unsigned OnStack = End - std::max(L.First, NumArgRegs);
        if (!StackPtr.getNode())
          StackPtr = DAG.getCopyFromReg(Chain, DL, Metag::A0StP, MVT::i32);
        SDValue Dst = DAG.getNode(ISD::ADD, DL, MVT::i32, StackPtr,
                                  DAG.getSignedConstant(L.Offset, DL,
                                                        MVT::i32));
        MemOpChains.push_back(
            DAG.getNode(MetagISD::COPY_WORDS, DL, MVT::Other, Chain, Dst, Arg,
                        DAG.getConstant(OnStack, DL, MVT::i32)));
      }
      continue;
    }
    if (Locs[I].isReg()) {
      RegsToPass.push_back({Locs[I].Reg, Arg});
      continue;
    }
    // Stack slots lie just below the stack pointer, inside the area the
    // frame reserves for outgoing arguments.
    if (!StackPtr.getNode())
      StackPtr = DAG.getCopyFromReg(Chain, DL, Metag::A0StP, MVT::i32);
    SDValue Ptr = DAG.getNode(ISD::ADD, DL, MVT::i32, StackPtr,
                              DAG.getSignedConstant(Locs[I].Offset, DL,
                                                    MVT::i32));
    MemOpChains.push_back(
        DAG.getStore(Chain, DL, Arg, Ptr, MachinePointerInfo()));
  }

  if (!MemOpChains.empty())
    Chain = DAG.getNode(ISD::TokenFactor, DL, MVT::Other, MemOpChains);

  SDValue Glue;
  for (const auto &[Reg, Val] : RegsToPass) {
    Chain = DAG.getCopyToReg(Chain, DL, Reg, Val, Glue);
    Glue = Chain.getValue(1);
  }

  if (const auto *G = dyn_cast<GlobalAddressSDNode>(Callee))
    Callee = DAG.getTargetGlobalAddress(G->getGlobal(), DL, MVT::i32);
  else if (const auto *E = dyn_cast<ExternalSymbolSDNode>(Callee))
    Callee = DAG.getTargetExternalSymbol(E->getSymbol(), MVT::i32);

  SmallVector<SDValue, 8> Ops;
  Ops.push_back(Chain);
  Ops.push_back(Callee);
  for (const auto &[Reg, Val] : RegsToPass)
    Ops.push_back(DAG.getRegister(Reg, Val.getValueType()));

  const TargetRegisterInfo *TRI = MF.getSubtarget().getRegisterInfo();
  const uint32_t *Mask = TRI->getCallPreservedMask(MF, CLI.CallConv);
  assert(Mask && "missing call-preserved mask");
  Ops.push_back(DAG.getRegisterMask(Mask));

  if (Glue.getNode())
    Ops.push_back(Glue);

  SDVTList NodeTys = DAG.getVTList(MVT::Other, MVT::Glue);
  Chain = DAG.getNode(MetagISD::CALL, DL, NodeTys, Ops);
  Glue = Chain.getValue(1);

  Chain = DAG.getCALLSEQ_END(Chain, NumBytes, 0, Glue, DL);
  Glue = Chain.getValue(1);

  assert(Ins.size() <= std::size(RetRegs) && "too many result registers");
  for (unsigned I = 0, E = Ins.size(); I != E; ++I) {
    Chain = DAG.getCopyFromReg(Chain, DL, RetRegs[I], MVT::i32, Glue)
                .getValue(1);
    Glue = Chain.getValue(2);
    InVals.push_back(Chain.getValue(0));
  }

  return Chain;
}

// Inline assembly: "r" is a D0 register, which is what inline assembly
// written for this backend expects.  A register named in braces is found by
// the generic code.
std::pair<unsigned, const TargetRegisterClass *>
MetagTargetLowering::getRegForInlineAsmConstraint(const TargetRegisterInfo *TRI,
                                                  StringRef Constraint,
                                                  MVT VT) const {
  if (Constraint == "r")
    return std::make_pair(0U, &Metag::GPRRegClass);
  return TargetLowering::getRegForInlineAsmConstraint(TRI, Constraint, VT);
}

bool MetagTargetLowering::CanLowerReturn(
    CallingConv::ID CallConv, MachineFunction &MF, bool IsVarArg,
    const SmallVectorImpl<ISD::OutputArg> &Outs, LLVMContext &Context,
    const Type *RetTy) const {
  // D0Re0 and D1Re0; anything larger is returned through memory.
  return Outs.size() <= std::size(RetRegs);
}

SDValue
MetagTargetLowering::LowerReturn(SDValue Chain, CallingConv::ID CallConv,
                                 bool IsVarArg,
                                 const SmallVectorImpl<ISD::OutputArg> &Outs,
                                 const SmallVectorImpl<SDValue> &OutVals,
                                 const SDLoc &DL, SelectionDAG &DAG) const {
  MachineFunction &MF = DAG.getMachineFunction();
  SDValue Glue;
  SmallVector<SDValue, 4> RetOps(1, Chain);

  assert(Outs.size() <= std::size(RetRegs) && "too many result registers");
  for (unsigned I = 0, E = Outs.size(); I != E; ++I) {
    Chain = DAG.getCopyToReg(Chain, DL, RetRegs[I], OutVals[I], Glue);
    Glue = Chain.getValue(1);
    RetOps.push_back(DAG.getRegister(RetRegs[I], MVT::i32));
  }

  // A function with a hidden struct-return pointer hands it back in D0Re0.
  if (MF.getFunction().hasStructRetAttr()) {
    auto *FuncInfo = MF.getInfo<MetagMachineFunctionInfo>();
    Register Reg = FuncInfo->getSRetReturnReg();
    assert(Reg && "sret virtual register not created in the entry block");
    SDValue Val = DAG.getCopyFromReg(Chain, DL, Reg, MVT::i32);
    Chain = DAG.getCopyToReg(Chain, DL, Metag::D0Re0, Val, Glue);
    Glue = Chain.getValue(1);
    RetOps.push_back(DAG.getRegister(Metag::D0Re0, MVT::i32));
  }

  RetOps[0] = Chain;
  if (Glue.getNode())
    RetOps.push_back(Glue);

  return DAG.getNode(MetagISD::RET_GLUE, DL, MVT::Other, RetOps);
}
