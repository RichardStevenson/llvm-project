; Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
; See https://llvm.org/LICENSE.txt for license information.
; SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
;
; Values in both data units.  The late pass that moves results into D1 is
; off here, so what is checked is what selection and allocation do.
;
; RUN: llc -mtriple=metag -verify-machineinstrs -metag-peephole-retarget=0 < %s | FileCheck %s

; An argument that arrives in D1Ar1 is used where it is, as a base address.
; CHECK-LABEL: _store_arg:
; CHECK:       SETD{{[[:space:]]+}}[D1Ar1], D0Ar2
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define void @store_arg(ptr %p, i32 %v) {
  store i32 %v, ptr %p
  ret void
}

; A stored argument from D1Ar3, at a base in D1Ar1.
; CHECK-LABEL: _store_d1:
; CHECK:       SETD{{[[:space:]]+}}[D1Ar1+#8], D1Ar3
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define void @store_d1(ptr %p, i32 %a, i32 %v) {
  %q = getelementptr i32, ptr %p, i32 2
  store i32 %v, ptr %q
  ret void
}

declare void @take(i32, i32)

; Constants for arguments are made in their argument registers.
; CHECK-LABEL: _const_args:
; CHECK:       SETL{{[[:space:]]+}}[A0StP++], D0FrT, D1RtP
; CHECK-NEXT:  MOVT{{[[:space:]]+}}D1Ar1, #4660
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Ar2, #7
; CHECK-NEXT:  CALLR{{[[:space:]]+}}D1RtP, _take
; CHECK-NEXT:  GETL{{[[:space:]]+}}D0FrT, D1RtP, [--A0StP]
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define void @const_args() {
  call void @take(i32 305397760, i32 7)
  ret void
}
