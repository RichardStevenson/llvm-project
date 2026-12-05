! crt0.S - start-up code for the Metag execution tests
!
! Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
! See https://llvm.org/LICENSE.txt for license information.
! SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
!
! The loader starts one thread at _start with the stack pointer already set.
! A test reports (tag, value) pairs by writing two words to a port that the
! emulator logs.  After main returns, the pair (0xdead0000, result) marks
! the end of the run.  REPORT_HI and REPORT_LO are the halves of the port
! address (set with --defsym).

	.text
	.global	_start
_start:
	CALLR	D1RtP, _main
	MOVT	D0Ar2, #REPORT_HI
	ADD	D0Ar2, D0Ar2, #REPORT_LO
	MOVT	D0Ar4, #0xdead
	SETD	[D0Ar2], D0Ar4
	SETD	[D0Ar2+#4], D0Re0
$Lstop:
	B	$Lstop

! unsigned ticks(void): the core's free-running timer.
	.global	_ticks
_ticks:
	MOV	D0Re0, TXTIMER
	MOV	PC, D1RtP

! void spin(unsigned n): n >= 1 turns of a three-instruction loop, used to
! find how many instructions one timer tick is worth.
	.global	_spin
_spin:
	SUB	D1Ar1, D1Ar1, #1
	CMP	D1Ar1, #0
	BNE	_spin
	MOV	PC, D1RtP
