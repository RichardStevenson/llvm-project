//===-- MetagSubtarget.cpp - Metag subtarget ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "MetagSubtarget.h"
#include "MetagSelectionDAGInfo.h"
#include "llvm/MC/TargetRegistry.h"

using namespace llvm;

#define DEBUG_TYPE "metag-subtarget"

#define GET_SUBTARGETINFO_TARGET_DESC
#define GET_SUBTARGETINFO_CTOR
#include "MetagGenSubtargetInfo.inc"

void MetagSubtarget::anchor() {}

static StringRef cpuOrDefault(StringRef CPU) {
  return CPU.empty() ? StringRef("generic") : CPU;
}

MetagSubtarget::MetagSubtarget(const Triple &TT, const std::string &CPU,
                               const std::string &FS, const TargetMachine &TM)
    : MetagGenSubtargetInfo(TT, cpuOrDefault(CPU), /*TuneCPU*/ cpuOrDefault(CPU),
                            FS),
      InstrInfo(*this), TLInfo(TM, *this), FrameLowering(*this) {
  ParseSubtargetFeatures(cpuOrDefault(CPU), /*TuneCPU*/ cpuOrDefault(CPU), FS);
  TSInfo = std::make_unique<MetagSelectionDAGInfo>();
}

MetagSubtarget::~MetagSubtarget() = default;

const SelectionDAGTargetInfo *MetagSubtarget::getSelectionDAGInfo() const {
  return TSInfo.get();
}
