; Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
; See https://llvm.org/LICENSE.txt for license information.
; SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
;
; __builtin_dcache_flush(p) as Clang emits it for META: the DCACHE
; instruction on the line at p, with a register holding 0 as its second
; operand, which is the form GCC 4.2.4 emits.
;
; RUN: llc -mtriple=metag -verify-machineinstrs < %s | FileCheck %s

; CHECK-LABEL: _flush:
; CHECK-DAG:   MOV{{[[:space:]]+}}[[ZERO:D[01][A-Za-z0-9.]+]], #0
; CHECK-DAG:   MOV{{[[:space:]]+}}[[ADDR:D[01][A-Za-z0-9.]+]], D1Ar1
; CHECK:       DCACHE {{\[}}[[ADDR]]{{\]}}, [[ZERO]]
; CHECK:       MOV{{[[:space:]]+}}PC, D1RtP
define void @flush(ptr %p) nounwind {
  call void asm sideeffect "DCACHE [$0], $1", "r,r,~{memory}"(ptr %p, i32 0)
  ret void
}

; One flush per 64-byte line, inside the loop.
; CHECK-LABEL: _lines:
; CHECK:       [[LOOP:\.LBB[0-9_]+]]:
; CHECK:       DCACHE {{\[}}D{{[01][A-Za-z0-9.]+}}{{\]}}, D{{[01][A-Za-z0-9.]+}}
; CHECK:       ADD{{[[:space:]]+}}[[A:D[01][A-Za-z0-9.]+]], [[A]], #64
; CHECK:       B{{[A-Z]+}}{{[[:space:]]+}}[[LOOP]]
define void @lines(i32 %a, i32 %end) nounwind {
entry:
  %c0 = icmp ult i32 %a, %end
  br i1 %c0, label %loop, label %done
loop:
  %x = phi i32 [ %a, %entry ], [ %n, %loop ]
  %p = inttoptr i32 %x to ptr
  call void asm sideeffect "DCACHE [$0], $1", "r,r,~{memory}"(ptr %p, i32 0)
  %n = add i32 %x, 64
  %c = icmp ult i32 %n, %end
  br i1 %c, label %loop, label %done
done:
  ret void
}

; The value at p is loaded again after the flush.
; CHECK-LABEL: _reload:
; CHECK:       GETD
; CHECK:       DCACHE
; CHECK:       GETD
define i32 @reload(ptr %p) nounwind {
  %x = load i32, ptr %p
  call void asm sideeffect "DCACHE [$0], $1", "r,r,~{memory}"(ptr %p, i32 0)
  %y = load i32, ptr %p
  %s = add i32 %x, %y
  ret i32 %s
}
