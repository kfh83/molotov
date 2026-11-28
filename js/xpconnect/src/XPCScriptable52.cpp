/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

/* The 52 nsIXPCScriptable, answered by a tear-off over the later one. */

#include "nsIXPCScriptable.h"

#include "js/CallArgs.h"
#include "js/GCVector.h"
#include "js/Id.h"
#include "js/RootingAPI.h"
#include "nsCOMPtr.h"
#include "nsReadableUtils.h"
#include "nsString.h"

namespace {

class XPCScriptable52TearOff final : public nsIXPCScriptable52 {
 public:
  NS_DECL_THREADSAFE_ISUPPORTS
  NS_DECL_NSIXPCSCRIPTABLE52

  explicit XPCScriptable52TearOff(nsIXPCScriptable* aInner) : mInner(aInner) {}

 private:
  ~XPCScriptable52TearOff() = default;

  nsCOMPtr<nsIXPCScriptable> mInner;
};

NS_IMPL_ADDREF(XPCScriptable52TearOff)
NS_IMPL_RELEASE(XPCScriptable52TearOff)

NS_IMETHODIMP
XPCScriptable52TearOff::QueryInterface(REFNSIID aIID, void** aResult) {
  if (aIID.Equals(NS_GET_IID(nsIXPCScriptable52))) {
    NS_ADDREF_THIS();
    *aResult = static_cast<nsIXPCScriptable52*>(this);
    return NS_OK;
  }
  return mInner->QueryInterface(aIID, aResult);
}

NS_IMETHODIMP
XPCScriptable52TearOff::GetClassName(char** aClassName) {
  nsAutoCString name;
  nsresult rv = mInner->GetClassName(name);
  NS_ENSURE_SUCCESS(rv, rv);
  *aClassName = ToNewCString(name);
  return NS_OK;
}

uint32_t XPCScriptable52TearOff::GetScriptableFlags() {
  static const struct {
    uint32_t mFlag;
    uint32_t mFlag52;
  } kFlags[] = {
      {XPC_SCRIPTABLE_WANT_PRECREATE, nsIXPCScriptable52::WANT_PRECREATE},
      {XPC_SCRIPTABLE_WANT_NEWENUMERATE, nsIXPCScriptable52::WANT_NEWENUMERATE},
      {XPC_SCRIPTABLE_WANT_RESOLVE, nsIXPCScriptable52::WANT_RESOLVE},
      {XPC_SCRIPTABLE_WANT_FINALIZE, nsIXPCScriptable52::WANT_FINALIZE},
      {XPC_SCRIPTABLE_WANT_CALL, nsIXPCScriptable52::WANT_CALL},
      {XPC_SCRIPTABLE_WANT_CONSTRUCT, nsIXPCScriptable52::WANT_CONSTRUCT},
      {XPC_SCRIPTABLE_WANT_HASINSTANCE, nsIXPCScriptable52::WANT_HASINSTANCE},
      {XPC_SCRIPTABLE_USE_JSSTUB_FOR_ADDPROPERTY,
       nsIXPCScriptable52::USE_JSSTUB_FOR_ADDPROPERTY},
      {XPC_SCRIPTABLE_USE_JSSTUB_FOR_DELPROPERTY,
       nsIXPCScriptable52::USE_JSSTUB_FOR_DELPROPERTY},
      {XPC_SCRIPTABLE_DONT_ENUM_QUERY_INTERFACE,
       nsIXPCScriptable52::DONT_ENUM_QUERY_INTERFACE},
      {XPC_SCRIPTABLE_ALLOW_PROP_MODS_DURING_RESOLVE,
       nsIXPCScriptable52::ALLOW_PROP_MODS_DURING_RESOLVE},
      {XPC_SCRIPTABLE_IS_GLOBAL_OBJECT, nsIXPCScriptable52::IS_GLOBAL_OBJECT},
      {XPC_SCRIPTABLE_DONT_REFLECT_INTERFACE_NAMES,
       nsIXPCScriptable52::DONT_REFLECT_INTERFACE_NAMES},
  };

  uint32_t flags = mInner->GetScriptableFlags();
  uint32_t flags52 = 0;
  for (const auto& entry : kFlags) {
    if (flags & entry.mFlag) {
      flags52 |= entry.mFlag52;
    }
  }
  return flags52;
}

const js::Class* XPCScriptable52TearOff::GetClass() {
  return mInner->GetJSClass();
}

NS_IMETHODIMP
XPCScriptable52TearOff::PreCreate(nsISupports* aNativeObj, JSContext* aCx,
                                  JSObject* aGlobalObj, JSObject** aParentObj) {
  return mInner->PreCreate(aNativeObj, aCx, aGlobalObj, aParentObj);
}

// Later versions have no add/get/set-property or enumerate hooks, so the 52
// flags asking for them are never set.
NS_IMETHODIMP
XPCScriptable52TearOff::AddProperty(nsIXPConnectWrappedNative* aWrapper,
                                    JSContext* aCx, JSObject* aObj, jsid aId,
                                    JS::Handle<JS::Value> aVal,
                                    bool* aRetval) {
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP
XPCScriptable52TearOff::GetProperty(nsIXPConnectWrappedNative* aWrapper,
                                    JSContext* aCx, JSObject* aObj, jsid aId,
                                    JS::Value* aVp, bool* aRetval) {
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP
XPCScriptable52TearOff::SetProperty(nsIXPConnectWrappedNative* aWrapper,
                                    JSContext* aCx, JSObject* aObj, jsid aId,
                                    JS::Value* aVp, bool* aRetval) {
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP
XPCScriptable52TearOff::Enumerate(nsIXPConnectWrappedNative* aWrapper,
                                  JSContext* aCx, JSObject* aObj,
                                  bool* aRetval) {
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP
XPCScriptable52TearOff::NewEnumerate(nsIXPConnectWrappedNative* aWrapper,
                                     JSContext* aCx, JSObject* aObj,
                                     JS::AutoIdVector& aProperties,
                                     bool* aRetval) {
  return mInner->NewEnumerate(aWrapper, aCx, aObj,
                              JS::MutableHandleIdVector(&aProperties),
                              /* enumerableOnly = */ false, aRetval);
}

NS_IMETHODIMP
XPCScriptable52TearOff::Resolve(nsIXPConnectWrappedNative* aWrapper,
                                JSContext* aCx, JSObject* aObj, jsid aId,
                                bool* aResolvedp, bool* aRetval) {
  return mInner->Resolve(aWrapper, aCx, aObj, aId, aResolvedp, aRetval);
}

NS_IMETHODIMP
XPCScriptable52TearOff::Finalize(nsIXPConnectWrappedNative* aWrapper,
                                 JSFreeOp* aFop, JSObject* aObj) {
  return mInner->Finalize(aWrapper, aFop, aObj);
}

NS_IMETHODIMP
XPCScriptable52TearOff::Call(nsIXPConnectWrappedNative* aWrapper,
                             JSContext* aCx, JSObject* aObj,
                             const JS::CallArgs& aArgs, bool* aRetval) {
  return mInner->Call(aWrapper, aCx, aObj, aArgs, aRetval);
}

NS_IMETHODIMP
XPCScriptable52TearOff::Construct(nsIXPConnectWrappedNative* aWrapper,
                                  JSContext* aCx, JSObject* aObj,
                                  const JS::CallArgs& aArgs, bool* aRetval) {
  return mInner->Construct(aWrapper, aCx, aObj, aArgs, aRetval);
}

NS_IMETHODIMP
XPCScriptable52TearOff::HasInstance(nsIXPConnectWrappedNative* aWrapper,
                                    JSContext* aCx, JSObject* aObj,
                                    JS::Handle<JS::Value> aVal, bool* aBp,
                                    bool* aRetval) {
  return mInner->HasInstance(aWrapper, aCx, aObj, aVal, aBp, aRetval);
}

// Later versions create prototypes without a scriptable hook.
NS_IMETHODIMP
XPCScriptable52TearOff::PostCreatePrototype(JSContext* aCx, JSObject* aProto) {
  return NS_OK;
}

}  // namespace

nsIXPCScriptable52* NS_NewXPCScriptable52TearOff(nsIXPCScriptable* aInner) {
  return new XPCScriptable52TearOff(aInner);
}
