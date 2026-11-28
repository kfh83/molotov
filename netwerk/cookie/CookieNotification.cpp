/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "CookieNotification.h"
#include "mozilla/dom/BrowsingContext.h"
#include "nsICookieNotification.h"
#include "nsICookie2.h"

namespace mozilla::net {

NS_IMETHODIMP
CookieNotification::GetAction(nsICookieNotification::Action* aResult) {
  *aResult = mAction;
  return NS_OK;
}

NS_IMETHODIMP
CookieNotification::GetCookie(nsICookie153** aResult) {
  NS_ENSURE_ARG_POINTER(aResult);

  *aResult = mCookie;
  NS_IF_ADDREF(*aResult);

  return NS_OK;
}

NS_IMETHODIMP CookieNotification::GetBaseDomain(nsACString& aBaseDomain) {
  aBaseDomain = mBaseDomain;

  return NS_OK;
}

NS_IMETHODIMP CookieNotification::GetIsThirdParty(bool* aResult) {
  NS_ENSURE_ARG_POINTER(aResult);

  *aResult = mIsThirdParty;
  return NS_OK;
}

NS_IMETHODIMP
CookieNotification::GetBatchDeletedCookies(nsIArray** aResult) {
  NS_ENSURE_ARG_POINTER(aResult);
  NS_ENSURE_TRUE(mAction == nsICookieNotification::COOKIES_BATCH_DELETED,
                 NS_ERROR_NOT_AVAILABLE);

  *aResult = mBatchDeletedCookies;
  NS_IF_ADDREF(*aResult);

  return NS_OK;
}

NS_IMETHODIMP
CookieNotification::GetBrowsingContextId(uint64_t* aResult) {
  *aResult = mBrowsingContextId;
  return NS_OK;
}

NS_IMETHODIMP
CookieNotification::GetBrowsingContext(dom::BrowsingContext** aResult) {
  *aResult = dom::BrowsingContext::Get(mBrowsingContextId).take();
  return NS_OK;
}

NS_IMETHODIMP
CookieNotification::GetOperationID(nsID** aOperationID) {
  NS_ENSURE_ARG_POINTER(aOperationID);
  *aOperationID = mOperationID ? mOperationID->Clone() : nullptr;
  return NS_OK;
}

// static
const char16_t* CookieNotification::LegacyData(
    nsICookieNotification::Action aAction) {
  switch (aAction) {
    case nsICookieNotification::COOKIE_DELETED:
      return u"deleted";
    case nsICookieNotification::COOKIE_ADDED:
      return u"added";
    case nsICookieNotification::COOKIE_CHANGED:
      return u"changed";
    case nsICookieNotification::ALL_COOKIES_CLEARED:
      return u"cleared";
    case nsICookieNotification::COOKIES_BATCH_DELETED:
      return u"batch-deleted";
  }
  return u"";
}

NS_IMPL_ADDREF(CookieNotification)
NS_IMPL_RELEASE(CookieNotification)

NS_INTERFACE_MAP_BEGIN(CookieNotification)
  NS_INTERFACE_MAP_ENTRY(nsICookieNotification)
  NS_INTERFACE_MAP_ENTRY(nsISupports)
  // 52 observers read the subject as the cookie or the deleted-cookie array.
  if (mCookie && (aIID.Equals(NS_GET_IID(nsICookie2)) ||
                  aIID.Equals(NS_GET_IID(nsICookie)))) {
    return mCookie->QueryInterface(aIID, aInstancePtr);
  } else if (mBatchDeletedCookies && aIID.Equals(NS_GET_IID(nsIArray))) {
    return mBatchDeletedCookies->QueryInterface(aIID, aInstancePtr);
  } else
NS_INTERFACE_MAP_END

}  // namespace mozilla::net
