# CMakeLists.txt - build rules for the Metag target
#
# Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
# See https://llvm.org/LICENSE.txt for license information.
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

add_llvm_component_group(Metag)

set(LLVM_TARGET_DEFINITIONS Metag.td)

tablegen(LLVM MetagGenAsmWriter.inc -gen-asm-writer)
tablegen(LLVM MetagGenDAGISel.inc -gen-dag-isel)
tablegen(LLVM MetagGenInstrInfo.inc -gen-instr-info)
tablegen(LLVM MetagGenRegisterInfo.inc -gen-register-info)
tablegen(LLVM MetagGenSDNodeInfo.inc -gen-sd-node-info)
tablegen(LLVM MetagGenSubtargetInfo.inc -gen-subtarget)

add_public_tablegen_target(MetagCommonTableGen)

add_llvm_target(MetagCodeGen
  MetagAsmPrinter.cpp
  MetagFrameLowering.cpp
  MetagISelDAGToDAG.cpp
  MetagISelLowering.cpp
  MetagInstrInfo.cpp
  MetagMCInstLower.cpp
  MetagMachineFunctionInfo.cpp
  MetagPeephole.cpp
  MetagRegisterInfo.cpp
  MetagSelectionDAGInfo.cpp
  MetagSoftFloatOrder.cpp
  MetagSubtarget.cpp
  MetagTargetMachine.cpp
  MetagTargetTransformInfo.cpp

  LINK_COMPONENTS
  Analysis
  AsmPrinter
  CodeGen
  CodeGenTypes
  Core
  MC
  MetagDesc
  MetagInfo
  Scalar
  SelectionDAG
  Support
  Target
  TargetParser
  TransformUtils

  ADD_TO_COMPONENT
  Metag
  )

add_subdirectory(MCTargetDesc)
add_subdirectory(TargetInfo)
