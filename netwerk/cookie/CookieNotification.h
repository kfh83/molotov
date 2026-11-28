/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef mozilla_net_CookieNotification_h
#define mozilla_net_CookieNotification_h

#include "nsIArray.h"
#include "nsICookieNotification.h"
#include "nsICookie.h"
#include "nsCOMPtr.h"
#include "nsTArray.h"
#include "nsString.h"

namespace mozilla::net {

class CookieNotification final : public nsICookieNotification {
 public:
  // nsISupports
  NS_DECL_ISUPPORTS
  NS_DECL_NSICOOKIENOTIFICATION

  // 52 sent the cookie (or the array of deleted cookies) as the subject and
  // the action as the data string; this returns that string.
  static const char16_t* LegacyData(nsICookieNotification::Action aAction);

  explicit CookieNotification(nsICookieNotification::Action aAction,
                              nsICookie153* aCookie,
                              const nsACString& aBaseDomain,
                              bool aIsThirdParty = false,
                              nsIArray* aBatchDeletedCookies = nullptr,
                              uint64_t aBrowsingContextId = 0,
                              const nsID* aOperationID = nullptr)
      : mAction(aAction),
        mCookie(aCookie),
        mBaseDomain(aBaseDomain),
        mIsThirdParty(aIsThirdParty),
        mBatchDeletedCookies(aBatchDeletedCookies),
        mBrowsingContextId(aBrowsingContextId) {
    if (aOperationID) {
      mOperationID = aOperationID->Clone();
    }
  };

 private:
  nsICookieNotification::Action mAction;
  nsCOMPtr<nsICookie153> mCookie;
  nsCString mBaseDomain;
  bool mIsThirdParty;
  nsCOMPtr<nsIArray> mBatchDeletedCookies;
  uint64_t mBrowsingContextId = 0;
  nsID* mOperationID = nullptr;

  ~CookieNotification() {
    if (mOperationID) {
      free(mOperationID);
    }
  }
};

}  // namespace mozilla::net

#endif  // mozilla_net_CookieNotification_h
