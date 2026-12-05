; Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
; See https://llvm.org/LICENSE.txt for license information.
; SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
;
; Inline assembly: register, constant and memory operands, a register named in braces, clobbers.
;
; RUN: llc -mtriple=metag < %s | FileCheck %s

; CHECK-LABEL: _reg:
; CHECK:       MOV{{[[:space:]]+}}D0Re0, D1Ar1
; CHECK:       ADD{{[[:space:]]+}}D0Re0, D0Re0, #5
; CHECK:       MOV{{[[:space:]]+}}PC, D1RtP
define i32 @reg(i32 %a) {
  %r = call i32 asm "ADD $0, $1, #5", "=r,r"(i32 %a)
  ret i32 %r
}

; CHECK-LABEL: _imm:
; CHECK:       MOV{{[[:space:]]+}}D0Re0, D1Ar1
; CHECK:       ADD{{[[:space:]]+}}D0Re0, D0Re0, #21
; CHECK:       MOV{{[[:space:]]+}}PC, D1RtP
define i32 @imm(i32 %a) {
  %r = call i32 asm "ADD $0, $1, $2", "=r,r,i"(i32 %a, i32 21)
  ret i32 %r
}

; CHECK-LABEL: _mem:
; CHECK:       MOV{{[[:space:]]+}}D0Re0, D1Ar1
; CHECK:       GETD{{[[:space:]]+}}D0Re0, [D0Re0]
; CHECK:       MOV{{[[:space:]]+}}PC, D1RtP
define i32 @mem(ptr %p) {
  %r = call i32 asm "GETD $0, $1", "=r,*m"(ptr elementtype(i32) %p)
  ret i32 %r
}

; CHECK-LABEL: _tied:
; CHECK:       MOV{{[[:space:]]+}}D0Re0, D1Ar1
; CHECK:       ADD{{[[:space:]]+}}D0Re0, D0Re0, #7
; CHECK:       MOV{{[[:space:]]+}}PC, D1RtP
define i32 @tied(i32 %a) {
  %r = call i32 asm "ADD $0, $0, #7", "=r,0"(i32 %a)
  ret i32 %r
}

; CHECK-LABEL: _named:
; CHECK:       ADD{{[[:space:]]+}}A0StP, A0StP, #8
; CHECK-NEXT:  SETD{{[[:space:]]+}}[A0StP+#-8], D0.5
; CHECK:       MOV{{[[:space:]]+}}D0.5, TXTIMER
; CHECK:       MOV{{[[:space:]]+}}D0Re0, D0.5
; CHECK-NEXT:  GETD{{[[:space:]]+}}D0.5, [A0StP+#-8]
; CHECK-NEXT:  SUB{{[[:space:]]+}}A0StP, A0StP, #8
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @named() {
  %r = call i32 asm "MOV $0, TXTIMER", "={D0.5}"()
  ret i32 %r
}

; CHECK-LABEL: _clobber:
; CHECK:       ADD{{[[:space:]]+}}A0StP, A0StP, #8
; CHECK-NEXT:  SETD{{[[:space:]]+}}[A0StP+#-8], D0.6
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Re0, D1Ar1
; CHECK:       SETD{{[[:space:]]+}}[D0Re0], D0Ar2
; CHECK:       GETD{{[[:space:]]+}}D0.6, [A0StP+#-8]
; CHECK-NEXT:  SUB{{[[:space:]]+}}A0StP, A0StP, #8
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define void @clobber(ptr %p, i32 %v) {
  call void asm sideeffect "SETD [$0], $1", "r,r,~{memory},~{D0.6}"(ptr %p, i32 %v)
  ret void
}
