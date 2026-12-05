//===-- MetagRegisterInfo.td - Metag register definitions -*- tablegen -*- ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// The META core keeps its general registers in separate units: two data
// units (D0, D1) and two address units (A0, A1).  An arithmetic instruction
// takes its operands from either data unit in most forms; a few forms
// (shifts by a register, sign extension, conditional forms with a
// constant, the 64-bit pairs) need their operands in one unit.  Values live
// in either data unit (class DR); the restricted forms use GPR, the D0 unit.
//
//===----------------------------------------------------------------------===//

class MetagReg<bits<16> Enc, string n> : Register<n> {
  let HWEncoding = Enc;
  let Namespace = "Metag";
}

// Data unit 0.
def D0Re0 : MetagReg<0, "D0Re0">;   // result, low word
def D0Ar6 : MetagReg<1, "D0Ar6">;   // argument slot 5
def D0Ar4 : MetagReg<2, "D0Ar4">;   // argument slot 3
def D0Ar2 : MetagReg<3, "D0Ar2">;   // argument slot 1
def D0FrT : MetagReg<4, "D0FrT">;   // call-clobbered temporary
def D0_5  : MetagReg<5, "D0.5">;    // callee-saved
def D0_6  : MetagReg<6, "D0.6">;    // callee-saved
def D0_7  : MetagReg<7, "D0.7">;    // callee-saved

// Data unit 1.
def D1Re0 : MetagReg<16, "D1Re0">;  // result, high word
def D1Ar5 : MetagReg<17, "D1Ar5">;  // argument slot 4
def D1Ar3 : MetagReg<18, "D1Ar3">;  // argument slot 2
def D1Ar1 : MetagReg<19, "D1Ar1">;  // argument slot 0
def D1RtP : MetagReg<20, "D1RtP">;  // return address
def D1_5  : MetagReg<21, "D1.5">;   // callee-saved
def D1_6  : MetagReg<22, "D1.6">;   // callee-saved
def D1_7  : MetagReg<23, "D1.7">;   // callee-saved

// Address units.
def A0StP : MetagReg<32, "A0StP">;  // stack pointer (the stack grows up)
def A0FrP : MetagReg<33, "A0FrP">;  // frame pointer (callee-saved)
def A0_2  : MetagReg<34, "A0.2">;   // reserved: frame-offset scratch
def A0_3  : MetagReg<35, "A0.3">;
def A1GbP : MetagReg<48, "A1GbP">;
def A1LbP : MetagReg<49, "A1LbP">;
def A1_2  : MetagReg<50, "A1.2">;
def A1_3  : MetagReg<51, "A1.3">;

def PC : MetagReg<64, "PC">;
// Condition flags, as one register for liveness.
def CC : MetagReg<65, "CC">;
// Hardware loop counter (a control register): BR branches while it is not
// zero and counts it down.
def TXRPT : MetagReg<66, "TXRPT">;

// The D0 unit: operands of the forms that need one unit.
def GPR : RegisterClass<"Metag", [i32], 32,
                        (add D0Re0, D0Ar2, D0Ar4, D0Ar6, D0FrT,
                             D0_5, D0_6, D0_7)>;

// The D1 unit, without the return address.
def D1R : RegisterClass<"Metag", [i32], 32,
                        (add D1Re0, D1Ar1, D1Ar3, D1Ar5, D1_5, D1_6, D1_7)>;

// Every general value lives in a register of this class: either data unit.
// Call-clobbered registers first, each D0 register next to its D1 partner;
// then the callee-saved ones in pairs, because a pair is saved as one
// 64-bit word whether one half is used or both.
def DR : RegisterClass<"Metag", [i32], 32,
                       (add D0Re0, D1Re0, D0Ar2, D1Ar1, D0Ar4, D1Ar3, D0Ar6,
                            D1Ar5, D0FrT, D0_5, D1_5, D0_6, D1_6, D0_7,
                            D1_7)>;

// Any register that MOV, GETx and SETx accept.
def AllRegs : RegisterClass<"Metag", [i32], 32,
                            (add GPR, D1R, D1RtP, A0StP, A0FrP, A0_2, A0_3,
                                 A1GbP, A1LbP, A1_2, A1_3)> {
  let isAllocatable = 0;
}

def CCR : RegisterClass<"Metag", [i32], 32, (add CC)> {
  let isAllocatable = 0;
  let CopyCost = -1;
}
