/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef mozilla_net_CookiePermission_h
#define mozilla_net_CookiePermission_h

#include "nsICookiePermission.h"
#include "nsIObserver.h"
#include "nsCOMPtr.h"

class nsIPermissionManager;
class nsIPrefBranch;
class mozIThirdPartyUtil153;

namespace mozilla {
namespace net {

// 52's nsCookiePermission (extensions/cookie), the service behind
// NS_COOKIEPERMISSION_CONTRACTID.
class CookiePermission final : public nsICookiePermission, public nsIObserver {
 public:
  NS_DECL_ISUPPORTS
  NS_DECL_NSICOOKIEPERMISSION
  NS_DECL_NSIOBSERVER

  CookiePermission() = default;

  bool Init();
  void PrefChanged(const char* aPref);

 private:
  ~CookiePermission() = default;

  bool EnsureInitialized() {
    return (mPermMgr != nullptr && mThirdPartyUtil != nullptr) || Init();
  }

  nsCOMPtr<nsIPermissionManager> mPermMgr;
  nsCOMPtr<mozIThirdPartyUtil153> mThirdPartyUtil;

  // lifetime limit specified in seconds
  int64_t mCookiesLifetimeSec = INT64_MAX;
  // pref for how long cookies are stored
  uint8_t mCookiesLifetimePolicy = 0;  // ACCEPT_NORMALLY
};

}  // namespace net
}  // namespace mozilla

#endif  // mozilla_net_CookiePermission_h
