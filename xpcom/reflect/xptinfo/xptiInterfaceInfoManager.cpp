/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

/* nsIInterfaceInfo and nsIInterfaceInfoManager over the static typelib. */

#include "mozilla/XPTInterfaceInfoManager.h"

#include <string.h>

#include "nsCOMPtr.h"
#include "nsID.h"
#include "nsISupportsImpl.h"
#include "js/Value.h"

using namespace mozilla;

namespace {

class xptiInterfaceInfo final : public nsIInterfaceInfo {
 public:
  NS_DECL_THREADSAFE_ISUPPORTS
  NS_DECL_NSIINTERFACEINFO

  explicit xptiInterfaceInfo(const nsXPTInterfaceInfo* aInfo) : mInfo(aInfo) {}

 private:
  ~xptiInterfaceInfo() = default;

  nsresult TypeForParam(uint16_t aMethodIndex, const nsXPTParamInfo* aParam,
                        uint16_t aDimension, const nsXPTType** aType);
  nsresult InterfaceForParam(uint16_t aMethodIndex,
                             const nsXPTParamInfo* aParam,
                             const nsXPTInterfaceInfo** aInfo);

  const nsXPTInterfaceInfo* mInfo;
};

NS_IMPL_ISUPPORTS(xptiInterfaceInfo, nsIInterfaceInfo)

static bool IsArrayType(const nsXPTType& aType) {
  return aType.Tag() == TD_LEGACY_ARRAY || aType.Tag() == TD_ARRAY;
}

nsresult xptiInterfaceInfo::TypeForParam(uint16_t aMethodIndex,
                                         const nsXPTParamInfo* aParam,
                                         uint16_t aDimension,
                                         const nsXPTType** aType) {
  if (aMethodIndex >= mInfo->MethodCount() || !aParam) {
    return NS_ERROR_INVALID_ARG;
  }
  const nsXPTType* type = &aParam->Type();
  for (uint16_t i = 0; i < aDimension; i++) {
    if (!IsArrayType(*type)) {
      return NS_ERROR_INVALID_ARG;
    }
    type = &type->ArrayElementType();
  }
  *aType = type;
  return NS_OK;
}

nsresult xptiInterfaceInfo::InterfaceForParam(
    uint16_t aMethodIndex, const nsXPTParamInfo* aParam,
    const nsXPTInterfaceInfo** aInfo) {
  if (aMethodIndex >= mInfo->MethodCount() || !aParam) {
    return NS_ERROR_INVALID_ARG;
  }
  const nsXPTType* type = &aParam->Type();
  while (IsArrayType(*type)) {
    type = &type->ArrayElementType();
  }
  if (type->Tag() != TD_INTERFACE_TYPE) {
    return NS_ERROR_INVALID_ARG;
  }
  *aInfo = type->GetInterface();
  // A declared interface may be missing from the typelib.
  return *aInfo ? NS_OK : NS_ERROR_FAILURE;
}

NS_IMETHODIMP
xptiInterfaceInfo::GetName(char** aName) {
  *aName = moz_xstrdup(mInfo->Name());
  return NS_OK;
}

NS_IMETHODIMP
xptiInterfaceInfo::GetInterfaceIID(nsIID** aIID) {
  *aIID = mInfo->IID().Clone();
  return NS_OK;
}

NS_IMETHODIMP
xptiInterfaceInfo::IsScriptable(bool* aResult) {
  *aResult = mInfo->IsScriptable();
  return NS_OK;
}

NS_IMETHODIMP
xptiInterfaceInfo::IsBuiltinClass(bool* aResult) {
  *aResult = mInfo->IsBuiltinClass();
  return NS_OK;
}

NS_IMETHODIMP
xptiInterfaceInfo::GetParent(nsIInterfaceInfo** aParent) {
  *aParent = XPTInterfaceInfoManager::InfoFor(mInfo->GetParent()).take();
  return NS_OK;
}

NS_IMETHODIMP
xptiInterfaceInfo::GetMethodCount(uint16_t* aCount) {
  *aCount = mInfo->MethodCount();
  return NS_OK;
}

NS_IMETHODIMP
xptiInterfaceInfo::GetConstantCount(uint16_t* aCount) {
  *aCount = mInfo->ConstantCount();
  return NS_OK;
}

NS_IMETHODIMP
xptiInterfaceInfo::GetMethodInfo(uint16_t aIndex,
                                 const nsXPTMethodInfo** aInfo) {
  if (aIndex >= mInfo->MethodCount()) {
    *aInfo = nullptr;
    return NS_ERROR_INVALID_ARG;
  }
  *aInfo = &mInfo->Method(aIndex);
  return NS_OK;
}

NS_IMETHODIMP
xptiInterfaceInfo::GetMethodInfoForName(const char* aMethodName,
                                        uint16_t* aIndex,
                                        const nsXPTMethodInfo** aInfo) {
  for (uint16_t i = 0; i < mInfo->MethodCount(); i++) {
    const nsXPTMethodInfo& method = mInfo->Method(i);
    if (!method.IsSymbol() && strcmp(aMethodName, method.Name()) == 0) {
      *aIndex = i;
      *aInfo = &method;
      return NS_OK;
    }
  }
  *aIndex = 0;
  *aInfo = nullptr;
  return NS_ERROR_INVALID_ARG;
}

NS_IMETHODIMP
xptiInterfaceInfo::GetConstant(uint16_t aIndex,
                               JS::MutableHandle<JS::Value> aConstant,
                               char** aName) {
  if (aIndex >= mInfo->ConstantCount()) {
    return NS_ERROR_INVALID_ARG;
  }
  const nsXPTConstantInfo& constant = mInfo->Constant(aIndex);
  aConstant.set(constant.JSValue());
  *aName = moz_xstrdup(constant.Name());
  return NS_OK;
}

NS_IMETHODIMP
xptiInterfaceInfo::GetInfoForParam(uint16_t aMethodIndex,
                                   const nsXPTParamInfo* aParam,
                                   nsIInterfaceInfo** aResult) {
  const nsXPTInterfaceInfo* info;
  nsresult rv = InterfaceForParam(aMethodIndex, aParam, &info);
  if (NS_FAILED(rv)) {
    return rv;
  }
  *aResult = XPTInterfaceInfoManager::InfoFor(info).take();
  return NS_OK;
}

NS_IMETHODIMP
xptiInterfaceInfo::GetIIDForParam(uint16_t aMethodIndex,
                                  const nsXPTParamInfo* aParam,
                                  nsIID** aResult) {
  const nsXPTInterfaceInfo* info;
  nsresult rv = InterfaceForParam(aMethodIndex, aParam, &info);
  if (NS_FAILED(rv)) {
    return rv;
  }
  *aResult = info->IID().Clone();
  return NS_OK;
}

NS_IMETHODIMP
xptiInterfaceInfo::GetTypeForParam(uint16_t aMethodIndex,
                                   const nsXPTParamInfo* aParam,
                                   uint16_t aDimension, nsXPTType* aResult) {
  const nsXPTType* type;
  nsresult rv = TypeForParam(aMethodIndex, aParam, aDimension, &type);
  if (NS_FAILED(rv)) {
    return rv;
  }
  *aResult = *type;
  return NS_OK;
}

NS_IMETHODIMP
xptiInterfaceInfo::GetSizeIsArgNumberForParam(uint16_t aMethodIndex,
                                              const nsXPTParamInfo* aParam,
                                              uint16_t aDimension,
                                              uint8_t* aResult) {
  const nsXPTType* type;
  nsresult rv = TypeForParam(aMethodIndex, aParam, aDimension, &type);
  if (NS_FAILED(rv)) {
    return rv;
  }
  switch (type->Tag()) {
    case TD_LEGACY_ARRAY:
    case TD_PSTRING_SIZE_IS:
    case TD_PWSTRING_SIZE_IS:
      *aResult = type->ArgNum();
      return NS_OK;
    default:
      return NS_ERROR_INVALID_ARG;
  }
}

NS_IMETHODIMP
xptiInterfaceInfo::GetInterfaceIsArgNumberForParam(
    uint16_t aMethodIndex, const nsXPTParamInfo* aParam, uint8_t* aResult) {
  if (aMethodIndex >= mInfo->MethodCount() || !aParam) {
    return NS_ERROR_INVALID_ARG;
  }
  const nsXPTType* type = &aParam->Type();
  while (IsArrayType(*type)) {
    type = &type->ArrayElementType();
  }
  if (type->Tag() != TD_INTERFACE_IS_TYPE) {
    return NS_ERROR_INVALID_ARG;
  }
  *aResult = type->ArgNum();
  return NS_OK;
}

NS_IMETHODIMP
xptiInterfaceInfo::IsIID(const nsIID* aIID, bool* aResult) {
  *aResult = mInfo->IID().Equals(*aIID);
  return NS_OK;
}

NS_IMETHODIMP
xptiInterfaceInfo::GetNameShared(const char** aName) {
  *aName = mInfo->Name();
  return NS_OK;
}

NS_IMETHODIMP
xptiInterfaceInfo::GetIIDShared(const nsIID** aIID) {
  *aIID = &mInfo->IID();
  return NS_OK;
}

NS_IMETHODIMP
xptiInterfaceInfo::IsFunction(bool* aResult) {
  *aResult = mInfo->IsFunction();
  return NS_OK;
}

NS_IMETHODIMP
xptiInterfaceInfo::HasAncestor(const nsIID* aIID, bool* aResult) {
  *aResult = mInfo->HasAncestor(*aIID);
  return NS_OK;
}

NS_IMETHODIMP_(nsresult)
xptiInterfaceInfo::GetIIDForParamNoAlloc(uint16_t aMethodIndex,
                                         const nsXPTParamInfo* aParam,
                                         nsIID* aIID) {
  const nsXPTInterfaceInfo* info;
  nsresult rv = InterfaceForParam(aMethodIndex, aParam, &info);
  if (NS_FAILED(rv)) {
    return rv;
  }
  *aIID = info->IID();
  return NS_OK;
}

NS_IMETHODIMP
xptiInterfaceInfo::IsMainProcessScriptableOnly(bool* aResult) {
  *aResult = mInfo->IsMainProcessScriptableOnly();
  return NS_OK;
}

}  // namespace

NS_IMPL_ISUPPORTS(XPTInterfaceInfoManager, nsIInterfaceInfoManager)

/* static */
already_AddRefed<XPTInterfaceInfoManager> XPTInterfaceInfoManager::Create() {
  return do_AddRef(new XPTInterfaceInfoManager());
}

/* static */
already_AddRefed<nsIInterfaceInfo> XPTInterfaceInfoManager::InfoFor(
    const nsXPTInterfaceInfo* aInfo) {
  if (!aInfo) {
    return nullptr;
  }
  return do_AddRef(new xptiInterfaceInfo(aInfo));
}

NS_IMETHODIMP
XPTInterfaceInfoManager::GetInfoForIID(const nsIID* aIID,
                                       nsIInterfaceInfo** aResult) {
  NS_ENSURE_ARG_POINTER(aIID);
  *aResult = InfoFor(nsXPTInterfaceInfo::ByIID(*aIID)).take();
  return *aResult ? NS_OK : NS_ERROR_FAILURE;
}

NS_IMETHODIMP
XPTInterfaceInfoManager::GetInfoForName(const char* aName,
                                        nsIInterfaceInfo** aResult) {
  NS_ENSURE_ARG_POINTER(aName);
  *aResult = InfoFor(nsXPTInterfaceInfo::ByName(aName)).take();
  return *aResult ? NS_OK : NS_ERROR_FAILURE;
}
