; Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
; See https://llvm.org/LICENSE.txt for license information.
; SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
;
; An aggregate passed byval (Clang does so above 4096 bytes) takes the slots
; its words would: word P in slot First + Words - 1 - P, ending on an even
; slot.  The caller loads the words of register slots and copies the rest as
; a block with a loop (COPYW); the callee stores its register words above the
; incoming stack slots so that the aggregate is one block.  The offsets are
; those of the reference compiler for the same C (memcpy of the stack part
; to A0StP - 4080, D0Ar2 from +4096 down to D0Ar6 from +4080).
; The source offsets exceed the load offset range, so each is formed with an
; ADD and loaded through a register.
;
; RUN: llc -mtriple=metag < %s | FileCheck %s --check-prefix=LOOP
; RUN: llc -mtriple=metag < %s | FileCheck %s --check-prefix=REGS

declare void @g(i32, ptr byval([1025 x i32]) align 8)
declare void @g1(ptr byval([1100 x i32]) align 8)
declare void @gbig(ptr byval([65536 x i32]) align 8)

; One word in D1Ar1, then 1025 words in slots 1 to 1025: words 1024 to 1020
; in D0Ar2 to D0Ar6, words 0 to 1019 (4080 bytes) at A0StP - 4080.
; LOOP-LABEL: _pass:
; LOOP:       MOV{{[[:space:]]+}}[[N:[A-Za-z0-9.]+]], #1020
; LOOP:       GETD{{[[:space:]]+}}[[V:[A-Za-z0-9.]+]], [{{[A-Za-z0-9.]+}}+#4++]
; LOOP-NEXT:  SETD{{[[:space:]]+}}[{{[A-Za-z0-9.]+}}+#4++], [[V]]
; LOOP-NEXT:  SUBS{{[[:space:]]+}}[[C:[A-Za-z0-9.]+]], [[C]], #1
; LOOP-NEXT:  BNE
; LOOP:       CALLR{{[[:space:]]+}}D1RtP, _g
; REGS-LABEL: _pass:
; REGS:       BNE
; REGS:       ADD{{[[:space:]]+}}[[A0:[A-Za-z0-9.]+]], {{[A-Za-z0-9.]+}}, #4080
; REGS-NEXT:  GETD{{[[:space:]]+}}D0Ar6, {{\[}}[[A0]]{{\]}}
; REGS:       ADD{{[[:space:]]+}}[[A1:[A-Za-z0-9.]+]], {{[A-Za-z0-9.]+}}, #4084
; REGS-NEXT:  GETD{{[[:space:]]+}}D1Ar5, {{\[}}[[A1]]{{\]}}
; REGS:       ADD{{[[:space:]]+}}[[A2:[A-Za-z0-9.]+]], {{[A-Za-z0-9.]+}}, #4088
; REGS-NEXT:  GETD{{[[:space:]]+}}D0Ar4, {{\[}}[[A2]]{{\]}}
; REGS:       ADD{{[[:space:]]+}}[[A3:[A-Za-z0-9.]+]], {{[A-Za-z0-9.]+}}, #4092
; REGS-NEXT:  GETD{{[[:space:]]+}}D1Ar3, {{\[}}[[A3]]{{\]}}
; REGS:       ADD{{[[:space:]]+}}[[A4:[A-Za-z0-9.]+]], {{[A-Za-z0-9.]+}}, #4096
; REGS-NEXT:  GETD{{[[:space:]]+}}D0Ar2, {{\[}}[[A4]]{{\]}}
; REGS-NEXT:  MOV{{[[:space:]]+}}D1Ar1, #7
; REGS:       CALLR{{[[:space:]]+}}D1RtP, _g
define void @pass(ptr %p) {
  call void @g(i32 7, ptr byval([1025 x i32]) align 8 %p)
  ret void
}

; 1100 words from slot 0: words 1099 to 1094 in D1Ar1 to D0Ar6, the other
; 1094 (4376 bytes) at A0StP - 4376.
; LOOP-LABEL: _pass1:
; LOOP:       MOV{{[[:space:]]+}}{{[A-Za-z0-9.]+}}, #1094
; LOOP:       BNE
; LOOP:       CALLR{{[[:space:]]+}}D1RtP, _g1
; REGS-LABEL: _pass1:
; REGS:       BNE
; REGS:       ADD{{[[:space:]]+}}[[A10:[A-Za-z0-9.]+]], {{[A-Za-z0-9.]+}}, #4376
; REGS-NEXT:  GETD{{[[:space:]]+}}D0Ar6, {{\[}}[[A10]]{{\]}}
; REGS:       ADD{{[[:space:]]+}}[[A11:[A-Za-z0-9.]+]], {{[A-Za-z0-9.]+}}, #4396
; REGS-NEXT:  GETD{{[[:space:]]+}}D1Ar1, {{\[}}[[A11]]{{\]}}
; REGS:       CALLR{{[[:space:]]+}}D1RtP, _g1
define void @pass1(ptr %p) {
  call void @g1(ptr byval([1100 x i32]) align 8 %p)
  ret void
}

; 256K by value: the outgoing area alone is over 64K (262120 bytes =
; 4 * 65536 - 24 = 3 * 65536 + 65512), so this needs the large-frame patch.
; LOOP-LABEL: _passbig:
; LOOP:       ADDT{{[[:space:]]+}}A0StP, A0StP, #3
; LOOP:       MOV{{[[:space:]]+}}{{[A-Za-z0-9.]+}}, #65530
; LOOP:       BNE
; LOOP:       CALLR{{[[:space:]]+}}D1RtP, _gbig
define void @passbig(ptr %p) {
  call void @gbig(ptr byval([65536 x i32]) align 8 %p)
  ret void
}

; The callee: the five register words go above the incoming stack slots
; (slot S at entry + 20 - 4 * S), the frame is 24 bytes, and word 0 is at
; entry - 4080, that is A0StP - 4104 (as in the reference compiler).
; REGS-LABEL: _take:
; REGS:       ADD{{[[:space:]]+}}A0StP, A0StP, #24
; REGS-DAG:   SETD{{[[:space:]]+}}[A0StP+#-8], D0Ar2
; REGS-DAG:   SETD{{[[:space:]]+}}[A0StP+#-12], D1Ar3
; REGS-DAG:   SETD{{[[:space:]]+}}[A0StP+#-16], D0Ar4
; REGS-DAG:   SETD{{[[:space:]]+}}[A0StP+#-20], D1Ar5
; REGS-DAG:   SETD{{[[:space:]]+}}[A0StP+#-24], D0Ar6
; REGS-DAG:   GETD{{[[:space:]]+}}{{[A-Za-z0-9.]+}}, [A0StP+#-4104]
; REGS:       SUB{{[[:space:]]+}}A0StP, A0StP, #24
define i32 @take(i32 %a, ptr byval([1025 x i32]) align 8 %s) {
  %v0 = load volatile i32, ptr %s
  %q = getelementptr [1025 x i32], ptr %s, i32 0, i32 1024
  %v1 = load volatile i32, ptr %q
  %t = add i32 %a, %v0
  %r = add i32 %t, %v1
  ret i32 %r
}
