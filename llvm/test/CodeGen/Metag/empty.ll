; Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
; See https://llvm.org/LICENSE.txt for license information.
; SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
;
; Rung 0: an empty function becomes a bare return through D1RtP.
;
; RUN: llc -mtriple=metag < %s | FileCheck %s

; CHECK-LABEL: _empty:
; CHECK:       MOV{{[[:space:]]+}}PC, D1RtP
define void @empty() {
  ret void
}
