//===-- MetagInstrInfo.td - Metag instruction definitions -*- tablegen -*- ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// Instructions are described for assembly-text output only: there are no
// encodings.  The set is the smallest that covers integer C: move, add,
// subtract, logic, shifts, multiply, compare, branches, call and return,
// loads and stores with base plus offset, and 32-bit constants.
//
//===----------------------------------------------------------------------===//

//===----------------------------------------------------------------------===//
// Selection DAG nodes
//===----------------------------------------------------------------------===//

def SDT_MetagCall : SDTypeProfile<0, -1, [SDTCisVT<0, iPTR>]>;
def SDT_MetagCallSeqStart
    : SDCallSeqStart<[SDTCisVT<0, i32>, SDTCisVT<1, i32>]>;
def SDT_MetagCallSeqEnd : SDCallSeqEnd<[SDTCisVT<0, i32>, SDTCisVT<1, i32>]>;
def SDT_MetagWrapper
    : SDTypeProfile<1, 1, [SDTCisSameAs<0, 1>, SDTCisPtrTy<0>]>;
def SDT_MetagCmp : SDTypeProfile<0, 2, [SDTCisSameAs<0, 1>]>;
def SDT_MetagBrCC
    : SDTypeProfile<0, 2, [SDTCisVT<0, OtherVT>, SDTCisVT<1, i32>]>;
def SDT_MetagSelectCC
    : SDTypeProfile<1, 3, [SDTCisSameAs<0, 1>, SDTCisSameAs<1, 2>,
                           SDTCisVT<3, i32>]>;

def MetagRet : SDNode<"MetagISD::RET_GLUE", SDTNone,
                      [SDNPHasChain, SDNPOptInGlue, SDNPVariadic]>;
def MetagCall : SDNode<"MetagISD::CALL", SDT_MetagCall,
                       [SDNPHasChain, SDNPOutGlue, SDNPOptInGlue,
                        SDNPVariadic]>;
def callseq_start : SDNode<"ISD::CALLSEQ_START", SDT_MetagCallSeqStart,
                           [SDNPHasChain, SDNPOutGlue]>;
def callseq_end : SDNode<"ISD::CALLSEQ_END", SDT_MetagCallSeqEnd,
                         [SDNPHasChain, SDNPOptInGlue, SDNPOutGlue]>;
def MetagWrapper : SDNode<"MetagISD::Wrapper", SDT_MetagWrapper>;
def MetagCmp : SDNode<"MetagISD::CMP", SDT_MetagCmp, [SDNPOutGlue]>;
def MetagBrCC : SDNode<"MetagISD::BR_CC", SDT_MetagBrCC,
                       [SDNPHasChain, SDNPInGlue]>;
def MetagSelectCC : SDNode<"MetagISD::SELECT_CC", SDT_MetagSelectCC,
                           [SDNPInGlue]>;
// The low and high words of a 64-bit addition or subtraction: the carry
// (borrow) of the first goes to the second in the flags.
def SDT_MetagCarry : SDTypeProfile<1, 2, [SDTCisVT<0, i32>, SDTCisSameAs<0, 1>,
                                          SDTCisSameAs<0, 2>]>;
def MetagAddS : SDNode<"MetagISD::ADDS", SDT_MetagCarry, [SDNPOutGlue]>;
def MetagSubS : SDNode<"MetagISD::SUBS", SDT_MetagCarry, [SDNPOutGlue]>;
def MetagAddX : SDNode<"MetagISD::ADDX", SDT_MetagCarry, [SDNPInGlue]>;
def MetagSubX : SDNode<"MetagISD::SUBX", SDT_MetagCarry, [SDNPInGlue]>;
def SDT_MetagSetRpt : SDTypeProfile<0, 1, [SDTCisVT<0, i32>]>;
def SDT_MetagBrRpt : SDTypeProfile<0, 1, [SDTCisVT<0, OtherVT>]>;
def MetagSetRpt : SDNode<"MetagISD::SETRPT", SDT_MetagSetRpt,
                         [SDNPHasChain, SDNPSideEffect]>;
def MetagBrRpt : SDNode<"MetagISD::BRRPT", SDT_MetagBrRpt, [SDNPHasChain]>;
def MetagBrRptZ : SDNode<"MetagISD::BRRPTZ", SDT_MetagBrRpt, [SDNPHasChain]>;
// Copies words: destination, source, number of words (at least one), both
// addresses word-aligned.  The stack part of a large aggregate passed by
// value goes to its slots this way, inside the call sequence, where a call
// to memcpy cannot be.
def SDT_MetagCopyWords : SDTypeProfile<0, 3, [SDTCisVT<0, i32>,
                                              SDTCisVT<1, i32>,
                                              SDTCisVT<2, i32>]>;
def MetagCopyWords : SDNode<"MetagISD::COPY_WORDS", SDT_MetagCopyWords,
                            [SDNPHasChain, SDNPMayLoad, SDNPMayStore]>;
// __builtin_setjmp (result 0, or 1 after a longjmp) and __builtin_longjmp.
def SDT_MetagSetJmp : SDTypeProfile<1, 1, [SDTCisVT<0, i32>, SDTCisPtrTy<1>]>;
def SDT_MetagLongJmp : SDTypeProfile<0, 1, [SDTCisPtrTy<0>]>;
def MetagSjLjSetJmp : SDNode<"ISD::EH_SJLJ_SETJMP", SDT_MetagSetJmp,
                             [SDNPHasChain, SDNPSideEffect]>;
def MetagSjLjLongJmp : SDNode<"ISD::EH_SJLJ_LONGJMP", SDT_MetagLongJmp,
                              [SDNPHasChain, SDNPSideEffect]>;

// A 64-bit load or store of an 8-byte aligned word as one GETL or SETL: the
// low and high words, then the address.
def SDT_MetagGetL : SDTypeProfile<2, 1, [SDTCisVT<0, i32>, SDTCisVT<1, i32>,
                                         SDTCisPtrTy<2>]>;
def SDT_MetagSetL : SDTypeProfile<0, 3, [SDTCisVT<0, i32>, SDTCisVT<1, i32>,
                                         SDTCisPtrTy<2>]>;
def MetagGetL : SDNode<"MetagISD::GETL", SDT_MetagGetL,
                       [SDNPHasChain, SDNPMayLoad, SDNPMemOperand]>;
def MetagSetL : SDNode<"MetagISD::SETL", SDT_MetagSetL,
                       [SDNPHasChain, SDNPMayStore, SDNPMemOperand]>;

//===----------------------------------------------------------------------===//
// Operands and immediates
//===----------------------------------------------------------------------===//

// The 16-bit immediate field is either zero-extended or sign-extended (the
// assembler picks the extend bit), so one instruction covers -32768..65535.
def imm16 : PatLeaf<(imm), [{
  int64_t V = N->getSExtValue();
  return V >= -32768 && V <= 65535;
}]>;

// The three-register form with a small immediate takes 0..255.
def imm8u : PatLeaf<(imm), [{
  int64_t V = N->getSExtValue();
  return V >= 0 && V <= 255;
}]>;

def NegImm : SDNodeXForm<imm, [{
  return CurDAG->getTargetConstant(-N->getSExtValue(), SDLoc(N), MVT::i32);
}]>;
def imm8neg : PatLeaf<(imm), [{
  int64_t V = N->getSExtValue();
  return V >= -255 && V < 0;
}], NegImm>;

def immShift : PatLeaf<(imm), [{ return N->getZExtValue() < 32; }]>;

def HI16 : SDNodeXForm<imm, [{
  return CurDAG->getTargetConstant((N->getZExtValue() >> 16) & 0xffff,
                                   SDLoc(N), MVT::i32);
}]>;
def LO16 : SDNodeXForm<imm, [{
  return CurDAG->getTargetConstant(N->getZExtValue() & 0xffff, SDLoc(N),
                                   MVT::i32);
}]>;
def immHiOnly : PatLeaf<(imm), [{
  return (N->getZExtValue() & 0xffff) == 0;
}], HI16>;

// Base register plus constant offset.  The offset range depends on the
// access size, so there is one address pattern per size.
def memop : Operand<iPTR> {
  let PrintMethod = "printMemOperand";
  let MIOperandInfo = (ops AllRegs, i32imm);
}
def addrD : ComplexPattern<iPTR, 2, "selectAddrD", [], []>;
def addrW : ComplexPattern<iPTR, 2, "selectAddrW", [], []>;
def addrB : ComplexPattern<iPTR, 2, "selectAddrB", [], []>;

def brtarget : Operand<OtherVT>;
def calltarget : Operand<i32>;
def symop : Operand<i32>;
def ccop : Operand<i32> {
  let PrintMethod = "printCCOperand";
}

//===----------------------------------------------------------------------===//
// Instruction classes
//===----------------------------------------------------------------------===//

class MInst<dag outs, dag ins, string asmstr, list<dag> pattern>
    : Instruction {
  let Namespace = "Metag";
  let OutOperandList = outs;
  let InOperandList = ins;
  let AsmString = asmstr;
  let Pattern = pattern;
  let Size = 4;
}

class MPseudo<dag outs, dag ins, list<dag> pattern>
    : MInst<outs, ins, "", pattern> {
  let isPseudo = 1;
  let isCodeGenOnly = 1;
}

//===----------------------------------------------------------------------===//
// Call-frame pseudos
//===----------------------------------------------------------------------===//

let Defs = [A0StP], Uses = [A0StP] in {
def ADJCALLSTACKDOWN
    : MPseudo<(outs), (ins i32imm:$amt1, i32imm:$amt2),
              [(callseq_start timm:$amt1, timm:$amt2)]>;
def ADJCALLSTACKUP
    : MPseudo<(outs), (ins i32imm:$amt1, i32imm:$amt2),
              [(callseq_end timm:$amt1, timm:$amt2)]>;
}

// Address of a stack object; replaced once frame offsets are known.
def LEAFI : MPseudo<(outs DR:$dst), (ins memop:$addr), []> {
  let Size = 8;
}

//===----------------------------------------------------------------------===//
// Arithmetic and logic
//===----------------------------------------------------------------------===//

multiclass ALU<string mn, SDNode op, bit commutes> {
  let isCommutable = commutes in
  def rr : MInst<(outs DR:$dst), (ins DR:$a, DR:$b),
                 !strconcat(mn, "\t$dst, $a, $b"),
                 [(set DR:$dst, (op DR:$a, DR:$b))]>;
  let Constraints = "$a = $dst" in
  def ri : MInst<(outs DR:$dst), (ins DR:$a, i32imm:$imm),
                 !strconcat(mn, "\t$dst, $a, #$imm"),
                 [(set DR:$dst, (op DR:$a, imm16:$imm))]>;
}

defm ADD  : ALU<"ADD", add, 1>;
defm SUB  : ALU<"SUB", sub, 0>;
defm AND  : ALU<"AND", and, 1>;
defm OR   : ALU<"OR", or, 1>;
defm XOR  : ALU<"XOR", xor, 1>;
defm MULD : ALU<"MULD", mul, 1>;

// The same operations also setting the condition flags from the result.
// Nothing selects these; the peephole pass puts one in place of an
// operation whose result is then compared with zero.
// SrcRC is the class of the two sources of the register form: a shift by a
// register needs both in one unit.
multiclass ALUS<string mn, RegisterClass SrcRC = DR> {
  let Defs = [CC] in {
  def rrS : MInst<(outs DR:$dst), (ins SrcRC:$a, SrcRC:$b),
                  !strconcat(mn, "\t$dst, $a, $b"), []>;
  let Constraints = "$a = $dst" in
  def riS : MInst<(outs DR:$dst), (ins DR:$a, i32imm:$imm),
                  !strconcat(mn, "\t$dst, $a, #$imm"), []>;
  // Three registers with a small immediate, or a shift count.
  def ri8S : MInst<(outs DR:$dst), (ins DR:$a, i32imm:$imm),
                   !strconcat(mn, "\t$dst, $a, #$imm"), []>;
  }
}
defm ADD : ALUS<"ADDS">;
defm SUB : ALUS<"SUBS">;
defm AND : ALUS<"ANDS">;
defm OR  : ALUS<"ORS">;
defm XOR : ALUS<"XORS">;
defm LSL : ALUS<"LSLS", GPR>;
defm LSR : ALUS<"LSRS", GPR>;
defm ASR : ALUS<"ASRS", GPR>;

// Three-register forms with a small immediate avoid a copy.
let AddedComplexity = 2 in {
def ADDri8 : MInst<(outs DR:$dst), (ins DR:$a, i32imm:$imm),
                   "ADD\t$dst, $a, #$imm",
                   [(set DR:$dst, (add DR:$a, imm8u:$imm))]>;
def SUBri8 : MInst<(outs DR:$dst), (ins DR:$a, i32imm:$imm),
                   "SUB\t$dst, $a, #$imm",
                   [(set DR:$dst, (add DR:$a, imm8neg:$imm))]>;
def ANDri8 : MInst<(outs DR:$dst), (ins DR:$a, i32imm:$imm),
                   "AND\t$dst, $a, #$imm",
                   [(set DR:$dst, (and DR:$a, imm8u:$imm))]>;
}

// The low word of a 64-bit addition or subtraction sets the carry flag.
def : Pat<(MetagAddS DR:$a, DR:$b), (ADDrrS DR:$a, DR:$b)>;
def : Pat<(MetagSubS DR:$a, DR:$b), (SUBrrS DR:$a, DR:$b)>;
let AddedComplexity = 2 in {
def : Pat<(MetagAddS DR:$a, imm8u:$i), (ADDri8S DR:$a, imm8u:$i)>;
def : Pat<(MetagSubS DR:$a, imm8u:$i), (SUBri8S DR:$a, imm8u:$i)>;
}
// The high word adds (subtracts) the carry (borrow): CS is LO.
let Uses = [CC], Size = 8 in {
def ADDX : MInst<(outs DR:$dst), (ins DR:$a, DR:$b),
                 "ADD\t$dst, $a, $b\n\tADDCS\t$dst, $dst, #1",
                 [(set DR:$dst, (MetagAddX DR:$a, DR:$b))]>;
def SUBX : MInst<(outs DR:$dst), (ins DR:$a, DR:$b),
                 "SUB\t$dst, $a, $b\n\tSUBCS\t$dst, $dst, #1",
                 [(set DR:$dst, (MetagSubX DR:$a, DR:$b))]>;
// A high word of zero (a 32-bit value widened): no register for it.
let AddedComplexity = 2 in {
def ADDX0 : MInst<(outs DR:$dst), (ins DR:$a),
                  "MOV\t$dst, $a\n\tADDCS\t$dst, $dst, #1",
                  [(set DR:$dst, (MetagAddX DR:$a, 0))]>;
def SUBX0 : MInst<(outs DR:$dst), (ins DR:$a),
                  "MOV\t$dst, $a\n\tSUBCS\t$dst, $dst, #1",
                  [(set DR:$dst, (MetagSubX DR:$a, 0))]>;
}
}

def NEG : MInst<(outs DR:$dst), (ins DR:$a), "NEG\t$dst, $a",
                [(set DR:$dst, (ineg DR:$a))]>;
let Defs = [CC] in
def NEGS : MInst<(outs DR:$dst), (ins DR:$a), "NEGS\t$dst, $a", []>;

// By a register: both sources in one unit (D0 here), the result in either.
// By a constant: any units.
multiclass SHIFT<string mn, SDNode op> {
  def rr : MInst<(outs DR:$dst), (ins GPR:$a, GPR:$b),
                 !strconcat(mn, "\t$dst, $a, $b"),
                 [(set DR:$dst, (op GPR:$a, GPR:$b))]>;
  def ri : MInst<(outs DR:$dst), (ins DR:$a, i32imm:$imm),
                 !strconcat(mn, "\t$dst, $a, #$imm"),
                 [(set DR:$dst, (op DR:$a, immShift:$imm))]>;
}

defm LSL : SHIFT<"LSL", shl>;
defm LSR : SHIFT<"LSR", srl>;
defm ASR : SHIFT<"ASR", sra>;

// Signed minimum and maximum: the three registers in one unit (D0 here),
// no immediate form.  Whether they leave the flags alone is not known, so
// they are taken to change them.
let Defs = [CC], isCommutable = 1 in {
def MIN : MInst<(outs GPR:$dst), (ins GPR:$a, GPR:$b), "MIN\t$dst, $a, $b",
                [(set GPR:$dst, (smin GPR:$a, GPR:$b))]>;
def MAX : MInst<(outs GPR:$dst), (ins GPR:$a, GPR:$b), "MAX\t$dst, $a, $b",
                [(set GPR:$dst, (smax GPR:$a, GPR:$b))]>;
}

// Absolute value: source and destination in one unit (D0 here).  Taken to
// change the flags, as MIN and MAX are.
let Defs = [CC] in
def ABS : MInst<(outs GPR:$dst), (ins GPR:$a), "ABS\t$dst, $a",
                [(set GPR:$dst, (abs GPR:$a))]>;

// Source and destination in one unit (D0 here).
def XSDB : MInst<(outs GPR:$dst), (ins GPR:$a), "XSDB\t$dst, $a",
                 [(set GPR:$dst, (sext_inreg GPR:$a, i8))]>;
def XSDW : MInst<(outs GPR:$dst), (ins GPR:$a), "XSDW\t$dst, $a",
                 [(set GPR:$dst, (sext_inreg GPR:$a, i16))]>;

// Add or subtract a constant in any unit: stack-pointer and scratch
// arithmetic emitted by frame lowering.
let Constraints = "$a = $dst" in {
def ADDxi : MInst<(outs AllRegs:$dst), (ins AllRegs:$a, i32imm:$imm),
                  "ADD\t$dst, $a, #$imm", []>;
def SUBxi : MInst<(outs AllRegs:$dst), (ins AllRegs:$a, i32imm:$imm),
                  "SUB\t$dst, $a, #$imm", []>;
// The same on the high half: the immediate (0..65535) is shifted left by
// 16.  With ADDxi/SUBxi this reaches any 32-bit amount (frames over 64K).
def ADDTxi : MInst<(outs AllRegs:$dst), (ins AllRegs:$a, i32imm:$imm),
                   "ADDT\t$dst, $a, #$imm", []>;
def SUBTxi : MInst<(outs AllRegs:$dst), (ins AllRegs:$a, i32imm:$imm),
                   "SUBT\t$dst, $a, #$imm", []>;
}
// Register in any unit = stack pointer - (0..255).
def SUBsp : MInst<(outs AllRegs:$dst), (ins AllRegs:$a, i32imm:$imm),
                  "SUB\t$dst, $a, #$imm", []>;

//===----------------------------------------------------------------------===//
// Moves and constants
//===----------------------------------------------------------------------===//

let isMoveReg = 1 in
def MOVrr : MInst<(outs AllRegs:$dst), (ins AllRegs:$src),
                  "MOV\t$dst, $src", []>;

let isMoveImm = 1, isReMaterializable = 1, isAsCheapAsAMove = 1 in {
def MOVri : MInst<(outs DR:$dst), (ins i32imm:$imm), "MOV\t$dst, #$imm",
                  [(set DR:$dst, imm16:$imm)]>;
// Sets the high half; the low half becomes zero.
def MOVTri : MInst<(outs DR:$dst), (ins i32imm:$imm), "MOVT\t$dst, #$imm",
                   [(set DR:$dst, immHiOnly:$imm)]>;
}

// Any other 32-bit constant: high half, then add the low half.
def : Pat<(i32 imm:$v), (ADDri (MOVTri (HI16 imm:$v)), (LO16 imm:$v))>;

// Address of a symbol, in the same two steps.
def MOVThi : MInst<(outs DR:$dst), (ins symop:$sym),
                   "MOVT\t$dst, #HI($sym)", []>;
let Constraints = "$a = $dst" in
def ADDlo : MInst<(outs DR:$dst), (ins DR:$a, symop:$sym),
                  "ADD\t$dst, $a, #LO($sym)", []>;

def : Pat<(MetagWrapper tglobaladdr:$s),
          (ADDlo (MOVThi tglobaladdr:$s), tglobaladdr:$s)>;
def : Pat<(MetagWrapper texternalsym:$s),
          (ADDlo (MOVThi texternalsym:$s), texternalsym:$s)>;
def : Pat<(MetagWrapper tblockaddress:$s),
          (ADDlo (MOVThi tblockaddress:$s), tblockaddress:$s)>;
def : Pat<(MetagWrapper tjumptable:$s),
          (ADDlo (MOVThi tjumptable:$s), tjumptable:$s)>;
def : Pat<(MetagWrapper tconstpool:$s),
          (ADDlo (MOVThi tconstpool:$s), tconstpool:$s)>;


//===----------------------------------------------------------------------===//
// Loads and stores
//===----------------------------------------------------------------------===//

let canFoldAsLoad = 1, mayLoad = 1 in {
def GETD : MInst<(outs AllRegs:$dst), (ins memop:$addr),
                 "GETD\t$dst, $addr", []>;
def GETW : MInst<(outs DR:$dst), (ins memop:$addr), "GETW\t$dst, $addr",
                 [(set DR:$dst, (zextloadi16 addrW:$addr))]>;
def GETB : MInst<(outs DR:$dst), (ins memop:$addr), "GETB\t$dst, $addr",
                 [(set DR:$dst, (zextloadi8 addrB:$addr))]>;
}

let mayStore = 1 in {
def SETD : MInst<(outs), (ins AllRegs:$src, memop:$addr),
                 "SETD\t$addr, $src", []>;
def SETW : MInst<(outs), (ins DR:$src, memop:$addr), "SETW\t$addr, $src",
                 [(truncstorei16 DR:$src, addrW:$addr)]>;
def SETB : MInst<(outs), (ins DR:$src, memop:$addr), "SETB\t$addr, $src",
                 [(truncstorei8 DR:$src, addrB:$addr)]>;
}


// 64 bits from or to a D0/D1 pair (selected in MetagDAGToDAGISel::Select).
// The offset is a multiple of 8: -256..248, or 12 bits scaled by 8 from the
// stack or frame pointer.
let mayLoad = 1 in
def GETL : MInst<(outs DPair:$dst), (ins memop:$addr), "GETL\t$dst, $addr",
                 []>;
let mayStore = 1 in
def SETL : MInst<(outs), (ins DPair:$src, memop:$addr), "SETL\t$addr, $src",
                 []>;

// Post-increment: after the access the base register moves on by a
// constant, a multiple of the access size from -32 to 31 times it.  The
// assembler writes [Rb+#4++] for a word as [Rb++].
class postInc<int Size> : PatLeaf<(imm), "{ int64_t V = N->getSExtValue(); "
    "return V != 0 && V % " # Size # " == 0 && V >= -32 * " # Size #
    " && V < 32 * " # Size # "; }">;
def postIncD : postInc<4>;
def postIncW : postInc<2>;
def postIncB : postInc<1>;

let mayLoad = 1, Constraints = "$base = $wb" in {
def GETDpi : MInst<(outs DR:$dst, DR:$wb), (ins DR:$base, i32imm:$inc),
                   "GETD\t$dst, [$base+#$inc++]", []>;
def GETWpi : MInst<(outs DR:$dst, DR:$wb), (ins DR:$base, i32imm:$inc),
                   "GETW\t$dst, [$base+#$inc++]", []>;
def GETBpi : MInst<(outs DR:$dst, DR:$wb), (ins DR:$base, i32imm:$inc),
                   "GETB\t$dst, [$base+#$inc++]", []>;
}
let mayStore = 1, Constraints = "$base = $wb" in {
def SETDpi : MInst<(outs DR:$wb), (ins DR:$src, DR:$base, i32imm:$inc),
                   "SETD\t[$base+#$inc++], $src",
                   [(set DR:$wb, (post_store DR:$src, DR:$base,
                                             postIncD:$inc))]>;
def SETWpi : MInst<(outs DR:$wb), (ins DR:$src, DR:$base, i32imm:$inc),
                   "SETW\t[$base+#$inc++], $src",
                   [(set DR:$wb, (post_truncsti16 DR:$src, DR:$base,
                                                  postIncW:$inc))]>;
def SETBpi : MInst<(outs DR:$wb), (ins DR:$src, DR:$base, i32imm:$inc),
                   "SETB\t[$base+#$inc++], $src",
                   [(set DR:$wb, (post_truncsti8 DR:$src, DR:$base,
                                                 postIncB:$inc))]>;
}

// Loads from base + index register: base and index in one unit (D0 here),
// the result in either.  (Stores of this form need the value in another
// unit than the base, so they are not used.)
let mayLoad = 1 in {
def GETDrr : MInst<(outs DR:$dst), (ins GPR:$base, GPR:$idx),
                   "GETD\t$dst, [$base+$idx]", []>;
def GETWrr : MInst<(outs DR:$dst), (ins GPR:$base, GPR:$idx),
                   "GETW\t$dst, [$base+$idx]", []>;
def GETBrr : MInst<(outs DR:$dst), (ins GPR:$base, GPR:$idx),
                   "GETB\t$dst, [$base+$idx]", []>;
}
// A constant offset (base + immediate) is matched first.
def nonConstAdd : PatFrag<(ops node:$a, node:$b), (add node:$a, node:$b), [{
  return !isa<ConstantSDNode>(N->getOperand(1)) &&
         !isa<ConstantSDNode>(N->getOperand(0));
}]>;
let AddedComplexity = 20 in {
def : Pat<(i32 (load (nonConstAdd GPR:$a, GPR:$b))), (GETDrr GPR:$a, GPR:$b)>;
def : Pat<(i32 (zextloadi16 (nonConstAdd GPR:$a, GPR:$b))),
          (GETWrr GPR:$a, GPR:$b)>;
def : Pat<(i32 (extloadi16 (nonConstAdd GPR:$a, GPR:$b))),
          (GETWrr GPR:$a, GPR:$b)>;
def : Pat<(i32 (zextloadi8 (nonConstAdd GPR:$a, GPR:$b))),
          (GETBrr GPR:$a, GPR:$b)>;
def : Pat<(i32 (extloadi8 (nonConstAdd GPR:$a, GPR:$b))),
          (GETBrr GPR:$a, GPR:$b)>;
def : Pat<(i32 (sextloadi16 (nonConstAdd GPR:$a, GPR:$b))),
          (XSDW (GETWrr GPR:$a, GPR:$b))>;
def : Pat<(i32 (sextloadi8 (nonConstAdd GPR:$a, GPR:$b))),
          (XSDB (GETBrr GPR:$a, GPR:$b))>;
}

def : Pat<(i32 (load addrD:$addr)), (GETD addrD:$addr)>;
def : Pat<(store DR:$src, addrD:$addr), (SETD DR:$src, addrD:$addr)>;

def : Pat<(extloadi16 addrW:$addr), (GETW addrW:$addr)>;
def : Pat<(extloadi8 addrB:$addr), (GETB addrB:$addr)>;
def : Pat<(sextloadi16 addrW:$addr), (XSDW (GETW addrW:$addr))>;
def : Pat<(sextloadi8 addrB:$addr), (XSDB (GETB addrB:$addr))>;

//===----------------------------------------------------------------------===//
// Saving and restoring registers
//===----------------------------------------------------------------------===//

// The 64-bit store and load forms move D0.n and D1.n together.  Frame
// lowering saves the callee-saved registers this way: one instruction
// pushes every pair (named by its D0 half; the D1 halves are implicit
// operands) and raises the stack pointer past them.
let Defs = [A0StP], Uses = [A0StP], mayStore = 1 in {
def PUSH1 : MInst<(outs), (ins AllRegs:$a, AllRegs:$a1),
                  "SETL\t[A0StP++], $a, $a1", []>;
def PUSH2 : MInst<(outs), (ins AllRegs:$a, AllRegs:$b),
                  "MSETL\t[A0StP++], $a, $b", []>;
def PUSH3 : MInst<(outs), (ins AllRegs:$a, AllRegs:$b, AllRegs:$c),
                  "MSETL\t[A0StP++], $a, $b, $c", []>;
def PUSH4 : MInst<(outs), (ins AllRegs:$a, AllRegs:$b, AllRegs:$c,
                             AllRegs:$d),
                  "MSETL\t[A0StP++], $a, $b, $c, $d", []>;
}
// Lowers the stack pointer by one pair and loads it.
let Defs = [A0StP], Uses = [A0StP], mayLoad = 1 in
def POP1 : MInst<(outs AllRegs:$a, AllRegs:$a1), (ins),
                 "GETL\t$a, $a1, [--A0StP]", []>;
// Loads several pairs upwards from a base register, which moves past them.
let mayLoad = 1, Constraints = "$base = $wb" in {
def MGETL2 : MInst<(outs AllRegs:$a, AllRegs:$b, AllRegs:$wb),
                   (ins AllRegs:$base), "MGETL\t$a, $b, [$base++]", []>;
def MGETL3 : MInst<(outs AllRegs:$a, AllRegs:$b, AllRegs:$c, AllRegs:$wb),
                   (ins AllRegs:$base), "MGETL\t$a, $b, $c, [$base++]", []>;
def MGETL4 : MInst<(outs AllRegs:$a, AllRegs:$b, AllRegs:$c, AllRegs:$d,
                         AllRegs:$wb),
                   (ins AllRegs:$base), "MGETL\t$a, $b, $c, $d, [$base++]",
                   []>;
}

//===----------------------------------------------------------------------===//
// Compare, branch, select
//===----------------------------------------------------------------------===//

let Defs = [CC] in {
def CMPrr : MInst<(outs), (ins DR:$a, DR:$b), "CMP\t$a, $b",
                  [(MetagCmp DR:$a, DR:$b)]>;
def CMPri : MInst<(outs), (ins DR:$a, i32imm:$imm), "CMP\t$a, #$imm",
                  [(MetagCmp DR:$a, imm16:$imm)]>;
}

// Flags of (a AND b) without a result.
let Defs = [CC] in {
def TSTrr : MInst<(outs), (ins DR:$a, DR:$b), "TST\t$a, $b", []>;
def TSTri : MInst<(outs), (ins DR:$a, i32imm:$imm), "TST\t$a, #$imm", []>;
}

let isBranch = 1, isTerminator = 1 in {
let isBarrier = 1 in
def B : MInst<(outs), (ins brtarget:$dst), "B\t$dst", [(br bb:$dst)]>;

let Uses = [CC] in
def Bcc : MInst<(outs), (ins brtarget:$dst, ccop:$cc), "B$cc\t$dst",
                [(MetagBrCC bb:$dst, imm:$cc)]>;

let isBarrier = 1, isIndirectBranch = 1 in
def BRIND : MInst<(outs), (ins DR:$r), "MOV\tPC, $r", [(brind DR:$r)]>;
}

// The hardware loop.  TXRPT holds the number of turns still to come after
// the current one; BR branches and counts it down while it is not zero, and
// falls through when it is zero.  BRRPTZ is the reverse (branch when the
// loop is done), written as BR around an unconditional branch.
let hasSideEffects = 1, Defs = [TXRPT] in {
def SETRPT : MInst<(outs), (ins DR:$n), "MOV\tTXRPT, $n",
                   [(MetagSetRpt DR:$n)]>;
// The count is usually computed by a subtraction or an addition: those
// write TXRPT themselves.
let AddedComplexity = 2 in {
def SETRPTsub : MInst<(outs), (ins DR:$n, i32imm:$imm), "SUB\tTXRPT, $n, #$imm",
                      [(MetagSetRpt (add DR:$n, imm8neg:$imm))]>;
def SETRPTadd : MInst<(outs), (ins DR:$a, DR:$b), "ADD\tTXRPT, $a, $b",
                      [(MetagSetRpt (add DR:$a, DR:$b))]>;
}
}

let isBranch = 1, isTerminator = 1, Uses = [TXRPT], Defs = [TXRPT] in {
def BRRPT : MInst<(outs), (ins brtarget:$dst), "BR\t$dst",
                  [(MetagBrRpt bb:$dst)]>;
def BRRPTZ : MInst<(outs), (ins brtarget:$dst), "BR\t1f\n\tB\t$dst\n1:",
                   [(MetagBrRptZ bb:$dst)]> {
  let Size = 8;
}
}

// __builtin_setjmp and __builtin_longjmp: see emitSjLjSetJmp and
// emitSjLjLongJmp.  SJLJ_SETUP ends the block that calls setjmp; it makes
// the resume block a successor, clobbers every register and emits nothing.
let hasSideEffects = 1, usesCustomInserter = 1 in {
def SJLJ_SETJMP : MPseudo<(outs DR:$dst), (ins DR:$buf),
                          [(set DR:$dst, (MetagSjLjSetJmp DR:$buf))]>;
let isTerminator = 1, isBarrier = 1 in
def SJLJ_LONGJMP : MPseudo<(outs), (ins DR:$buf),
                           [(MetagSjLjLongJmp DR:$buf)]>;
}
let isTerminator = 1, hasSideEffects = 1, Size = 0 in
def SJLJ_SETUP : MPseudo<(outs), (ins brtarget:$dst), []>;

// Becomes a loop: see EmitInstrWithCustomInserter.
let usesCustomInserter = 1, Defs = [CC], mayLoad = 1, mayStore = 1 in
def COPYW : MPseudo<(outs), (ins DR:$dst, DR:$src, DR:$n),
                    [(MetagCopyWords DR:$dst, DR:$src, DR:$n)]>;

// Becomes a conditional branch around a copy.
let usesCustomInserter = 1, Uses = [CC] in
def SELECT : MPseudo<(outs DR:$dst), (ins DR:$t, DR:$f, i32imm:$cc),
                     [(set DR:$dst,
                           (MetagSelectCC DR:$t, DR:$f, imm:$cc))]>;

// Conditional forms: the destination changes only if the condition holds,
// so its old value is an input.  The peephole pass makes these from a
// branch around one instruction.
let Uses = [CC], Constraints = "$old = $dst" in {
def MOVcc : MInst<(outs AllRegs:$dst),
                  (ins AllRegs:$old, AllRegs:$src, ccop:$cc),
                  "MOV$cc\t$dst, $src", []>;
def ADDcc : MInst<(outs DR:$dst), (ins DR:$old, i32imm:$imm, ccop:$cc),
                  "ADD$cc\t$dst, $old, #$imm", []>;
def SUBcc : MInst<(outs DR:$dst), (ins DR:$old, i32imm:$imm, ccop:$cc),
                  "SUB$cc\t$dst, $old, #$imm", []>;
def ORcc : MInst<(outs DR:$dst), (ins DR:$old, i32imm:$imm, ccop:$cc),
                 "OR$cc\t$dst, $old, #$imm", []>;
def XORcc : MInst<(outs DR:$dst), (ins DR:$old, i32imm:$imm, ccop:$cc),
                  "XOR$cc\t$dst, $old, #$imm", []>;
}

// A register combined with a truth value (cc ? c : 0), or a choice between
// a register and itself combined with a constant: the conditional form,
// with no branch.  The conditions come in pairs, so x ^ 1 is the opposite.
def InvCC : SDNodeXForm<imm, [{
  return CurDAG->getTargetConstant(N->getZExtValue() ^ 1, SDLoc(N), MVT::i32);
}]>;
def selectCC1 : PatFrag<(ops node:$t, node:$f, node:$cc),
                        (MetagSelectCC node:$t, node:$f, node:$cc),
                        [{ return N->hasOneUse(); }]>;
multiclass CondOp<SDNode op, Instruction I, PatLeaf ImmTy> {
  def : Pat<(op DR:$a, (selectCC1 ImmTy:$c, (i32 0), imm:$cc)),
            (I DR:$a, ImmTy:$c, imm:$cc)>;
  def : Pat<(op DR:$a, (selectCC1 (i32 0), ImmTy:$c, imm:$cc)),
            (I DR:$a, ImmTy:$c, (InvCC imm:$cc))>;
  def : Pat<(MetagSelectCC (op DR:$a, ImmTy:$c), DR:$a, imm:$cc),
            (I DR:$a, ImmTy:$c, imm:$cc)>;
  def : Pat<(MetagSelectCC DR:$a, (op DR:$a, ImmTy:$c), imm:$cc),
            (I DR:$a, ImmTy:$c, (InvCC imm:$cc))>;
}
let AddedComplexity = 4 in {
defm : CondOp<or, ORcc, imm8u>;
defm : CondOp<xor, XORcc, imm8u>;
defm : CondOp<add, ADDcc, imm8u>;
defm : CondOp<add, SUBcc, imm8neg>;
def : Pat<(sub DR:$a, (selectCC1 imm8u:$c, (i32 0), imm:$cc)),
          (SUBcc DR:$a, imm8u:$c, imm:$cc)>;
def : Pat<(sub DR:$a, (selectCC1 (i32 0), imm8u:$c, imm:$cc)),
          (SUBcc DR:$a, imm8u:$c, (InvCC imm:$cc))>;
}

//===----------------------------------------------------------------------===//
// Call and return
//===----------------------------------------------------------------------===//

let isCall = 1, Defs = [D1RtP, CC] in {
def CALLR : MInst<(outs), (ins calltarget:$dst), "CALLR\tD1RtP, $dst", []>;
// An indirect call swaps the target, placed in D1RtP, with the PC.
def CALLreg : MInst<(outs), (ins DR:$r),
                    "MOV\tD1RtP, $r\n\tSWAP\tPC, D1RtP",
                    [(MetagCall DR:$r)]> {
  let Size = 8;
}
}

def : Pat<(MetagCall tglobaladdr:$dst), (CALLR tglobaladdr:$dst)>;
def : Pat<(MetagCall texternalsym:$dst), (CALLR texternalsym:$dst)>;

let isReturn = 1, isTerminator = 1, isBarrier = 1 in
def RET : MInst<(outs), (ins), "MOV\tPC, D1RtP", [(MetagRet)]>;
