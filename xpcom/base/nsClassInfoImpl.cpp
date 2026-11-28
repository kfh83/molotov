/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "nsIClassInfoImpl.h"
#include "nsCOMPtr.h"
#include "nsIXPCScriptable.h"
#include "nsReadableUtils.h"
#include "nsString.h"

nsresult NS_ClassInfo52GetInterfaces(nsIClassInfo153* aInfo, uint32_t* aCount,
                                     nsIID*** aArray) {
  *aCount = 0;
  *aArray = nullptr;

  nsTArray<nsIID> iids;
  nsresult rv = aInfo->GetInterfaces(iids);
  if (NS_FAILED(rv) || iids.IsEmpty()) {
    return rv;
  }

  auto** array =
      static_cast<nsIID**>(moz_xmalloc(iids.Length() * sizeof(nsIID*)));
  for (uint32_t i = 0; i < iids.Length(); ++i) {
    array[i] = iids[i].Clone();
  }
  *aCount = iids.Length();
  *aArray = array;
  return NS_OK;
}

static nsresult ClassInfoStringTo52(nsresult aRv, const nsACString& aString,
                                    char** aResult) {
  *aResult = NS_SUCCEEDED(aRv) && !aString.IsVoid() ? ToNewCString(aString)
                                                     : nullptr;
  return aRv;
}

nsresult NS_ClassInfo52GetContractID(nsIClassInfo153* aInfo,
                                     char** aContractID) {
  nsAutoCString contractID;
  nsresult rv = aInfo->GetContractID(contractID);
  return ClassInfoStringTo52(rv, contractID, aContractID);
}

nsresult NS_ClassInfo52GetClassDescription(nsIClassInfo153* aInfo,
                                           char** aClassDescription) {
  nsAutoCString description;
  nsresult rv = aInfo->GetClassDescription(description);
  return ClassInfoStringTo52(rv, description, aClassDescription);
}

nsresult NS_ClassInfo52GetScriptableHelper(nsIClassInfo153* aInfo,
                                           nsIXPCScriptable52** aHelper) {
  *aHelper = nullptr;
  nsCOMPtr<nsIXPCScriptable> helper;
  nsresult rv = aInfo->GetScriptableHelper(getter_AddRefs(helper));
  if (NS_FAILED(rv) || !helper) {
    return rv;
  }
  NS_ADDREF(*aHelper = NS_NewXPCScriptable52TearOff(helper));
  return NS_OK;
}

NS_IMETHODIMP_(MozExternalRefCountType)
GenericClassInfo::AddRef() { return 2; }

NS_IMETHODIMP_(MozExternalRefCountType)
GenericClassInfo::Release() { return 1; }

NS_IMPL_QUERY_INTERFACE(GenericClassInfo, nsIClassInfo, nsIClassInfo153)

NS_IMETHODIMP
GenericClassInfo::GetInterfaces(nsTArray<nsIID>& aArray) {
  return mData->getinterfaces(aArray);
}

NS_IMETHODIMP
GenericClassInfo::GetScriptableHelper(nsIXPCScriptable** aHelper) {
  if (mData->getscriptablehelper) {
    return mData->getscriptablehelper(aHelper);
  }
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP
GenericClassInfo::GetContractID(nsACString& aContractID) {
  NS_ERROR("GetContractID not implemented");
  aContractID.SetIsVoid(true);
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP
GenericClassInfo::GetClassDescription(nsACString& aDescription) {
  aDescription.SetIsVoid(true);
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP
GenericClassInfo::GetClassID(nsCID** aClassID) {
  NS_ERROR("GetClassID not implemented");
  *aClassID = nullptr;
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP
GenericClassInfo::GetFlags(uint32_t* aFlags) {
  *aFlags = mData->flags;
  return NS_OK;
}

NS_IMETHODIMP
GenericClassInfo::GetClassIDNoAlloc(nsCID* aClassIDNoAlloc) {
  *aClassIDNoAlloc = mData->cid;
  return NS_OK;
}
