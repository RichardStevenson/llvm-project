//===-- Metag.cpp - Implement Metag target feature support ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "Metag.h"
#include "clang/Basic/MacroBuilder.h"

using namespace clang;
using namespace clang::targets;

const char *const MetagTargetInfo::GCCRegNames[] = {
    "D0Re0", "D0Ar6", "D0Ar4", "D0Ar2", "D0FrT", "D0.5",  "D0.6",  "D0.7",
    "D1Re0", "D1Ar5", "D1Ar3", "D1Ar1", "D1RtP", "D1.5",  "D1.6",  "D1.7",
    "A0StP", "A0FrP", "A0.2",  "A0.3",  "A1GbP", "A1LbP", "A1.2",  "A1.3"};

ArrayRef<const char *> MetagTargetInfo::getGCCRegNames() const {
  return llvm::ArrayRef(GCCRegNames);
}

void MetagTargetInfo::getTargetDefines(const LangOptions &Opts,
                                       MacroBuilder &Builder) const {
  Builder.defineMacro("__metag__");
  Builder.defineMacro("__METAG__");
  Builder.defineMacro("__ELF__");
}
