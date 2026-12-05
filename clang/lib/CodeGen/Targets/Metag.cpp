//===- Metag.cpp ----------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// Imagination META ABI, as observed from the code the vendor's GCC 4.2.4
// port produces:
//
//  * Arguments occupy word-sized slots: six in registers, then the stack,
//    which grows upwards, so later slots have lower addresses.
//  * An aggregate of at most four bytes takes one slot.  A larger one takes
//    one slot a word, the words in reverse order, and ends on an even slot;
//    on the stack that is its memory image on an 8-byte boundary.  The
//    backend does the placement: here the aggregate becomes an array of
//    words, or, above 4096 bytes, a byval pointer that the backend puts
//    into the same slots (an array of so many values is no way to carry
//    kilobytes).
//  * An aggregate of at most eight bytes is returned in D0Re0 (first word)
//    and D1Re0 (second word); a larger one through a hidden pointer that
//    takes the first slot.
//  * va_list is a single pointer.  It starts one word above the first
//    unnamed slot and va_arg moves it down before reading.
//
//===----------------------------------------------------------------------===//

#include "ABIInfoImpl.h"
#include "TargetInfo.h"

using namespace clang;
using namespace clang::CodeGen;

namespace {
class MetagABIInfo : public DefaultABIInfo {
public:
  MetagABIInfo(CodeGen::CodeGenTypes &CGT) : DefaultABIInfo(CGT) {}

  void computeInfo(CGFunctionInfo &FI) const override {
    if (!getCXXABI().classifyReturnType(FI))
      FI.getReturnInfo() = classifyReturnType(FI.getReturnType());
    for (auto &I : FI.arguments())
      I.info = classifyArgumentType(I.type);
  }

  ABIArgInfo classifyReturnType(QualType RetTy) const;
  ABIArgInfo classifyArgumentType(QualType Ty) const;

  RValue EmitVAArg(CodeGenFunction &CGF, Address VAListAddr, QualType Ty,
                   AggValueSlot Slot) const override;
};

class MetagTargetCodeGenInfo : public TargetCodeGenInfo {
public:
  MetagTargetCodeGenInfo(CodeGen::CodeGenTypes &CGT)
      : TargetCodeGenInfo(std::make_unique<MetagABIInfo>(CGT)) {}
};
} // end anonymous namespace

ABIArgInfo MetagABIInfo::classifyArgumentType(QualType Ty) const {
  Ty = useFirstFieldIfTransparentUnion(Ty);

  if (!isAggregateTypeForABI(Ty))
    return DefaultABIInfo::classifyArgumentType(Ty);

  // A class the C++ ABI will not copy bitwise is passed by address.
  if (CGCXXABI::RecordArgABI RAA = getRecordArgABI(Ty, getCXXABI()))
    return getNaturalAlignIndirect(Ty, getDataLayout().getAllocaAddrSpace(),
                                   RAA == CGCXXABI::RAA_DirectInMemory);

  if (isEmptyRecord(getContext(), Ty, true))
    return ABIArgInfo::getIgnore();

  llvm::Type *Word = llvm::Type::getInt32Ty(getVMContext());
  uint64_t Words = (getContext().getTypeSize(Ty) + 31) / 32;
  if (Words <= 1)
    return ABIArgInfo::getDirect(Word);
  // Each word of an array is a value of its own on the way to its slot,
  // which is no way to carry kilobytes.  A larger aggregate goes as byval:
  // the same slots, but the backend copies the stack part as a block, as
  // the reference compiler does.  The backend's block starts on an 8-byte
  // boundary; a type aligned more than that is realigned by the callee.
  if (Words > 1024) {
    CharUnits Align = CharUnits::fromQuantity(8);
    return ABIArgInfo::getIndirect(
        Align, getDataLayout().getAllocaAddrSpace(), /*ByVal=*/true,
        /*Realign=*/getContext().getTypeAlignInChars(Ty) > Align);
  }
  return ABIArgInfo::getDirect(llvm::ArrayType::get(Word, Words));
}

ABIArgInfo MetagABIInfo::classifyReturnType(QualType RetTy) const {
  if (RetTy->isVoidType())
    return ABIArgInfo::getIgnore();

  if (!isAggregateTypeForABI(RetTy))
    return DefaultABIInfo::classifyReturnType(RetTy);

  if (isEmptyRecord(getContext(), RetTy, true))
    return ABIArgInfo::getIgnore();

  uint64_t Size = getContext().getTypeSize(RetTy);
  if (Size <= 32)
    return ABIArgInfo::getDirect(llvm::Type::getInt32Ty(getVMContext()));
  if (Size <= 64)
    return ABIArgInfo::getDirect(llvm::Type::getInt64Ty(getVMContext()));
  return getNaturalAlignIndirect(RetTy, getDataLayout().getAllocaAddrSpace());
}

RValue MetagABIInfo::EmitVAArg(CodeGenFunction &CGF, Address VAListAddr,
                               QualType Ty, AggValueSlot Slot) const {
  if (isEmptyRecord(getContext(), Ty, true))
    return Slot.asRValue();

  CGBuilderTy &Builder = CGF.Builder;
  // A byval aggregate lies in the slots like any other: not through a
  // pointer.
  ABIArgInfo AI = classifyArgumentType(Ty);
  bool IsIndirect = AI.isIndirect() && !AI.getIndirectByVal();
  TypeInfoChars Info = getContext().getTypeInfoInChars(Ty);
  CharUnits Word = CharUnits::fromQuantity(4);
  CharUnits Size = IsIndirect ? Word : Info.Width.alignTo(Word);

  // Step down over the argument; one of more than a word starts on an
  // 8-byte boundary.
  llvm::Value *Cur = Builder.CreateLoad(VAListAddr, "ap.cur");
  llvm::Value *Next = Builder.CreateGEP(
      CGF.Int8Ty, Cur, llvm::ConstantInt::getSigned(CGF.Int32Ty, -Size.getQuantity()),
      "ap.next");
  CharUnits Align = Word;
  if (Size > Word) {
    Next = Builder.CreateIntrinsic(
        llvm::Intrinsic::ptrmask, {Next->getType(), CGF.Int32Ty},
        {Next, llvm::ConstantInt::getSigned(CGF.Int32Ty, -8)}, nullptr,
        "ap.aligned");
    Align = CharUnits::fromQuantity(8);
  }
  Builder.CreateStore(Next, VAListAddr);

  llvm::Type *ElementTy = CGF.ConvertTypeForMem(Ty);
  if (IsIndirect) {
    Address PtrAddr(Next, CGF.DefaultPtrTy, Word);
    Address Addr(Builder.CreateLoad(PtrAddr), ElementTy, Info.Align);
    return CGF.EmitLoadOfAnyValue(CGF.MakeAddrLValue(Addr, Ty), Slot);
  }
  Address Addr(Next, ElementTy, std::min(Align, Info.Align));
  return CGF.EmitLoadOfAnyValue(CGF.MakeAddrLValue(Addr, Ty), Slot);
}

std::unique_ptr<TargetCodeGenInfo>
CodeGen::createMetagTargetCodeGenInfo(CodeGenModule &CGM) {
  return std::make_unique<MetagTargetCodeGenInfo>(CGM.getTypes());
}
