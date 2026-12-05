//===-- MetagMCTargetDesc.h - Metag target descriptions -*- C++ -*- ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIB_TARGET_METAG_MCTARGETDESC_METAGMCTARGETDESC_H
#define LLVM_LIB_TARGET_METAG_MCTARGETDESC_METAGMCTARGETDESC_H

#include "llvm/Support/DataTypes.h"

namespace llvm {
namespace MetagCC {
// Branch conditions, in the order the printer names them.
enum CondCode {
  EQ,
  NE,
  LT, // signed
  GE,
  GT,
  LE,
  LO, // unsigned
  HS,
  HI,
  LS,
  INVALID
};
} // namespace MetagCC
} // namespace llvm

#define GET_REGINFO_ENUM
#include "MetagGenRegisterInfo.inc"

#define GET_INSTRINFO_ENUM
#define GET_INSTRINFO_MC_HELPER_DECLS
#include "MetagGenInstrInfo.inc"

#define GET_SUBTARGETINFO_ENUM
#include "MetagGenSubtargetInfo.inc"

#endif // LLVM_LIB_TARGET_METAG_MCTARGETDESC_METAGMCTARGETDESC_H
