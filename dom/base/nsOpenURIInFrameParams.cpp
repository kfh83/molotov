/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "nsOpenURIInFrameParams.h"

#include "mozilla/BasePrincipal.h"
#include "mozilla/dom/Element.h"
#include "mozilla/dom/ReferrerInfo.h"
#include "nsNetUtil.h"
#include "mozilla/dom/ToJSValue.h"
#include "nsIContentSecurityPolicy.h"
#include "nsIOpenWindowInfo.h"
#include "nsIPolicyContainer.h"

NS_INTERFACE_MAP_BEGIN_CYCLE_COLLECTION(nsOpenURIInFrameParams)
  NS_INTERFACE_MAP_ENTRY(nsIOpenURIInFrameParams)
  NS_INTERFACE_MAP_ENTRY(nsIOpenURIInFrameParams153)
  NS_INTERFACE_MAP_ENTRY_AMBIGUOUS(nsISupports, nsIOpenURIInFrameParams153)
NS_INTERFACE_MAP_END

NS_IMPL_CYCLE_COLLECTION(nsOpenURIInFrameParams, mOpenerBrowser)

NS_IMPL_CYCLE_COLLECTING_ADDREF(nsOpenURIInFrameParams)
NS_IMPL_CYCLE_COLLECTING_RELEASE(nsOpenURIInFrameParams)

nsOpenURIInFrameParams::nsOpenURIInFrameParams(
    nsIOpenWindowInfo* aOpenWindowInfo, mozilla::dom::Element* aOpener)
    : mOpenWindowInfo(aOpenWindowInfo), mOpenerBrowser(aOpener) {}

nsOpenURIInFrameParams::~nsOpenURIInFrameParams() = default;

NS_IMETHODIMP
nsOpenURIInFrameParams::GetOpenWindowInfo(nsIOpenWindowInfo** aOpenWindowInfo) {
  NS_IF_ADDREF(*aOpenWindowInfo = mOpenWindowInfo);
  return NS_OK;
}

NS_IMETHODIMP
nsOpenURIInFrameParams::GetReferrerInfo(nsIReferrerInfo** aReferrerInfo) {
  NS_IF_ADDREF(*aReferrerInfo = mReferrerInfo);
  return NS_OK;
}

NS_IMETHODIMP
nsOpenURIInFrameParams::SetReferrerInfo(nsIReferrerInfo* aReferrerInfo) {
  mReferrerInfo = aReferrerInfo;
  return NS_OK;
}

NS_IMETHODIMP
nsOpenURIInFrameParams::GetIsPrivate(bool* aIsPrivate) {
  NS_ENSURE_ARG_POINTER(aIsPrivate);
  if (mIsPrivate.isSome()) {
    *aIsPrivate = *mIsPrivate;
    return NS_OK;
  }
  *aIsPrivate = mOpenWindowInfo &&
                mOpenWindowInfo->GetOriginAttributes().IsPrivateBrowsing();
  return NS_OK;
}

NS_IMETHODIMP
nsOpenURIInFrameParams::SetIsPrivate(bool aIsPrivate) {
  mIsPrivate = mozilla::Some(aIsPrivate);
  return NS_OK;
}

// 52's referrer is the referrer URI spec; the 153 referrer info carries it.
NS_IMETHODIMP
nsOpenURIInFrameParams::GetReferrer(nsAString& aReferrer) {
  aReferrer.Truncate();
  if (!mReferrerInfo) {
    return NS_OK;
  }
  nsCOMPtr<nsIURI> referrer;
  nsresult rv = mReferrerInfo->GetOriginalReferrer(getter_AddRefs(referrer));
  NS_ENSURE_SUCCESS(rv, rv);
  if (referrer) {
    nsAutoCString spec;
    rv = referrer->GetSpec(spec);
    NS_ENSURE_SUCCESS(rv, rv);
    CopyUTF8toUTF16(spec, aReferrer);
  }
  return NS_OK;
}

NS_IMETHODIMP
nsOpenURIInFrameParams::SetReferrer(const nsAString& aReferrer) {
  if (aReferrer.IsEmpty()) {
    mReferrerInfo = nullptr;
    return NS_OK;
  }
  nsCOMPtr<nsIURI> referrer;
  nsresult rv = NS_NewURI(getter_AddRefs(referrer), aReferrer);
  NS_ENSURE_SUCCESS(rv, rv);
  mReferrerInfo = new mozilla::dom::ReferrerInfo(referrer);
  return NS_OK;
}

NS_IMETHODIMP
nsOpenURIInFrameParams::GetTriggeringPrincipal(
    nsIPrincipal** aTriggeringPrincipal) {
  NS_ADDREF(*aTriggeringPrincipal = mTriggeringPrincipal);
  return NS_OK;
}

NS_IMETHODIMP
nsOpenURIInFrameParams::SetTriggeringPrincipal(
    nsIPrincipal* aTriggeringPrincipal) {
  NS_ENSURE_TRUE(aTriggeringPrincipal, NS_ERROR_INVALID_ARG);
  mTriggeringPrincipal = aTriggeringPrincipal;
  return NS_OK;
}

NS_IMETHODIMP
nsOpenURIInFrameParams::GetPolicyContainer(
    nsIPolicyContainer** aPolicyContainer) {
  NS_IF_ADDREF(*aPolicyContainer = mPolicyContainer);
  return NS_OK;
}

NS_IMETHODIMP
nsOpenURIInFrameParams::SetPolicyContainer(
    nsIPolicyContainer* aPolicyContainer) {
  NS_ENSURE_TRUE(aPolicyContainer, NS_ERROR_INVALID_ARG);
  mPolicyContainer = aPolicyContainer;
  return NS_OK;
}

nsresult nsOpenURIInFrameParams::GetOpenerBrowser(
    mozilla::dom::Element** aOpenerBrowser) {
  RefPtr<mozilla::dom::Element> owner = mOpenerBrowser;
  owner.forget(aOpenerBrowser);
  return NS_OK;
}

NS_IMETHODIMP
nsOpenURIInFrameParams::GetOpenerOriginAttributes(
    JSContext* aCx, JS::MutableHandle<JS::Value> aValue) {
  return mOpenWindowInfo->GetScriptableOriginAttributes(aCx, aValue);
}
