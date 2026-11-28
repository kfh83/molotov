/* -*- Mode: C++; tab-width: 8; indent-tabs-mode: nil; c-basic-offset: 2 -*- */
/* vim: set ts=8 sts=2 et sw=2 tw=80: */
/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "nsAtomService.h"

#include "mozilla/StaticMutex.h"
#include "mozilla/StringBuffer.h"
#include "nsAtom.h"
#include "nsHashKeys.h"
#include "nsISupportsImpl.h"
#include "nsTHashMap.h"

using mozilla::StaticMutex;
using mozilla::StaticMutexAutoLock;

namespace {

class nsAtomAdapter;

// Adapters by atom; entries are removed when an adapter dies, so script sees
// one nsIAtom per atom as in 52.
StaticMutex sAdapterLock MOZ_UNANNOTATED;
nsTHashMap<nsPtrHashKey<nsAtom>, nsAtomAdapter*>* sAdapters;

class nsAtomAdapter final : public nsIAtom {
 public:
  NS_IMETHOD QueryInterface(REFNSIID aIID, void** aResult) override;
  NS_IMETHOD_(MozExternalRefCountType) AddRef() override;
  NS_IMETHOD_(MozExternalRefCountType) Release() override;
  NS_DECL_NSIATOM

  explicit nsAtomAdapter(nsAtom* aAtom) : mAtom(aAtom) {
    if (aAtom->IsDynamic()) {
      mBuffer = aAtom->AsDynamic()->StringBuffer();
    } else {
      mBuffer = mozilla::StringBuffer::Create(
          static_cast<const char16_t*>(aAtom->GetUTF16String()),
          aAtom->GetLength());
    }
    mLength = aAtom->GetLength();
    mIsStatic = aAtom->IsStatic();
    mHash = aAtom->hash();
    mString = static_cast<char16_t*>(mBuffer->Data());
  }

  // Called with sAdapterLock held.
  void AddRefLocked() {
    ++mRefCnt;
    NS_LOG_ADDREF(this, mRefCnt, "nsAtomAdapter", sizeof(*this));
  }

 private:
  ~nsAtomAdapter() = default;

  nsrefcnt mRefCnt = 0;
  RefPtr<nsAtom> mAtom;
  RefPtr<mozilla::StringBuffer> mBuffer;
};

NS_IMPL_QUERY_INTERFACE(nsAtomAdapter, nsIAtom)

NS_IMETHODIMP_(MozExternalRefCountType)
nsAtomAdapter::AddRef() {
  StaticMutexAutoLock lock(sAdapterLock);
  AddRefLocked();
  return mRefCnt;
}

NS_IMETHODIMP_(MozExternalRefCountType)
nsAtomAdapter::Release() {
  {
    StaticMutexAutoLock lock(sAdapterLock);
    MOZ_ASSERT(mRefCnt > 0, "dup release");
    --mRefCnt;
    NS_LOG_RELEASE(this, mRefCnt, "nsAtomAdapter");
    if (mRefCnt) {
      return mRefCnt;
    }
    sAdapters->Remove(mAtom);
    if (!sAdapters->Count()) {
      delete sAdapters;
      sAdapters = nullptr;
    }
  }
  delete this;
  return 0;
}

NS_IMETHODIMP
nsAtomAdapter::ScriptableToString(nsAString& aResult) {
  mAtom->ToString(aResult);
  return NS_OK;
}

NS_IMETHODIMP
nsAtomAdapter::ToUTF8String(nsACString& aResult) {
  mAtom->ToUTF8String(aResult);
  return NS_OK;
}

NS_IMETHODIMP
nsAtomAdapter::ScriptableEquals(const nsAString& aString, bool* aResult) {
  *aResult = mAtom->Equals(aString);
  return NS_OK;
}

NS_IMETHODIMP_(size_t)
nsAtomAdapter::SizeOfIncludingThis(mozilla::MallocSizeOf aMallocSizeOf) {
  size_t n = aMallocSizeOf(this);
  if (mAtom->IsStatic()) {
    n += mBuffer->SizeOfIncludingThisIfUnshared(aMallocSizeOf);
  }
  return n;
}

}  // namespace

already_AddRefed<nsIAtom> NS_GetAtomAdapter(nsAtom* aAtom) {
  if (!aAtom) {
    return nullptr;
  }
  StaticMutexAutoLock lock(sAdapterLock);
  if (!sAdapters) {
    sAdapters = new nsTHashMap<nsPtrHashKey<nsAtom>, nsAtomAdapter*>();
  }
  nsAtomAdapter* adapter = sAdapters->LookupOrInsertWith(
      aAtom, [&] { return new nsAtomAdapter(aAtom); });
  adapter->AddRefLocked();
  return already_AddRefed<nsIAtom>(adapter);
}

already_AddRefed<nsAtom> NS_AtomFromAdapter(nsIAtom* aAtom) {
  if (!aAtom) {
    return nullptr;
  }
  return NS_Atomize(
      nsDependentString(aAtom->GetUTF16String(), aAtom->GetLength()));
}

NS_IMPL_ISUPPORTS(nsAtomService, nsIAtomService)

nsAtomService::nsAtomService()
{
}

nsresult
nsAtomService::GetAtom(const nsAString& aString, nsIAtom** aResult)
{
  RefPtr<nsAtom> atom = NS_Atomize(aString);
  *aResult = NS_GetAtomAdapter(atom).take();
  if (!*aResult) {
    return NS_ERROR_OUT_OF_MEMORY;
  }

  return NS_OK;
}
