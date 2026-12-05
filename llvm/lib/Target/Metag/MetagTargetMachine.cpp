//===-- MetagTargetMachine.cpp - Metag target machine ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "MetagTargetMachine.h"
#include "Metag.h"
#include "MetagMachineFunctionInfo.h"
#include "MetagTargetTransformInfo.h"
#include "TargetInfo/MetagTargetInfo.h"
#include "llvm/CodeGen/Passes.h"
#include "llvm/CodeGen/TargetLoweringObjectFileImpl.h"
#include "llvm/CodeGen/TargetPassConfig.h"
#include "llvm/MC/TargetRegistry.h"
#include "llvm/PassRegistry.h"
#include "llvm/Support/Compiler.h"
#include "llvm/Transforms/Scalar.h"
#include <optional>

using namespace llvm;

extern "C" LLVM_ABI LLVM_EXTERNAL_VISIBILITY void LLVMInitializeMetagTarget() {
  RegisterTargetMachine<MetagTargetMachine> X(getTheMetagTarget());
  PassRegistry &PR = *PassRegistry::getPassRegistry();
  initializeMetagAsmPrinterPass(PR);
  initializeMetagDAGToDAGISelLegacyPass(PR);
}

static Reloc::Model getEffectiveRelocModel(std::optional<Reloc::Model> RM) {
  return RM.value_or(Reloc::Static);
}

MetagTargetMachine::MetagTargetMachine(const Target &T, const Triple &TT,
                                       StringRef CPU, StringRef FS,
                                       const TargetOptions &Options,
                                       std::optional<Reloc::Model> RM,
                                       std::optional<CodeModel::Model> CM,
                                       CodeGenOptLevel OL, bool JIT)
    : CodeGenTargetMachineImpl(T, TT.computeDataLayout(), TT, CPU, FS, Options,
                               getEffectiveRelocModel(RM),
                               getEffectiveCodeModel(CM, CodeModel::Small), OL),
      TLOF(std::make_unique<TargetLoweringObjectFileELF>()),
      Subtarget(TT, std::string(CPU), std::string(FS), *this) {
  initAsmInfo();
}

MetagTargetMachine::~MetagTargetMachine() = default;

namespace {
class MetagPassConfig : public TargetPassConfig {
public:
  MetagPassConfig(MetagTargetMachine &TM, PassManagerBase &PM)
      : TargetPassConfig(TM, PM) {}

  MetagTargetMachine &getMetagTargetMachine() const {
    return getTM<MetagTargetMachine>();
  }

  void addIRPasses() override;
  bool addPreISel() override;
  bool addInstSelector() override;
  void addPreEmitPass() override;
};
} // namespace

TargetPassConfig *MetagTargetMachine::createPassConfig(PassManagerBase &PM) {
  return new MetagPassConfig(*this, PM);
}

MachineFunctionInfo *MetagTargetMachine::createMachineFunctionInfo(
    BumpPtrAllocator &Allocator, const Function &F,
    const TargetSubtargetInfo *STI) const {
  return MetagMachineFunctionInfo::create<MetagMachineFunctionInfo>(Allocator,
                                                                    F, STI);
}

void MetagPassConfig::addIRPasses() {
  TargetPassConfig::addIRPasses();
  // Loop strength reduction writes a loop's exit values again from the
  // last turn's operands (for example the product of the last turn
  // computed once more after the loop), which keeps those operands live
  // around the loop; common subexpressions bring back the values made in
  // the loop.
  if (getOptLevel() != CodeGenOptLevel::None) {
    addPass(createEarlyCSEPass());
    // The running value of a soft-float accumulation as the first operand.
    addPass(createMetagSoftFloatOrderPass());
  }
}

TargetTransformInfo
MetagTargetMachine::getTargetTransformInfo(const Function &F) const {
  return TargetTransformInfo(std::make_unique<MetagTTIImpl>(this, F));
}

// Counted loops without calls count in TXRPT (MetagTTIImpl decides which).
bool MetagPassConfig::addPreISel() {
  if (getOptLevel() != CodeGenOptLevel::None)
    addPass(createHardwareLoopsLegacyPass());
  return false;
}

bool MetagPassConfig::addInstSelector() {
  addPass(createMetagISelDag(getMetagTargetMachine(), getOptLevel()));
  return false;
}

// The peephole pass wants the final order of the blocks and real registers.
void MetagPassConfig::addPreEmitPass() {
  if (getOptLevel() != CodeGenOptLevel::None)
    addPass(createMetagPeepholePass());
}
