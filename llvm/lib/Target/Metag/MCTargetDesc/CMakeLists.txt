# CMakeLists.txt - build rules for the Metag MC layer
#
# Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
# See https://llvm.org/LICENSE.txt for license information.
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

add_llvm_component_library(LLVMMetagDesc
  MetagInstPrinter.cpp
  MetagMCAsmInfo.cpp
  MetagMCTargetDesc.cpp

  LINK_COMPONENTS
  MC
  MetagInfo
  Support
  TargetParser

  ADD_TO_COMPONENT
  Metag
  )
