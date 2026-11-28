/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "CookiePermission.h"

#include "mozIThirdPartyUtil.h"
#include "mozilla/OriginAttributes.h"
#include "mozilla/Preferences.h"
#include "nsCRT.h"
#include "nsICookie2.h"
#include "nsICookieManager.h"
#include "nsIChannel.h"
#include "nsIPermissionManager.h"
#include "nsIPrefBranch.h"
#include "nsIProtocolHandler.h"
#include "nsIURI.h"
#include "nsNetCID.h"
#include "nsNetUtil.h"
#include "nsServiceManagerUtils.h"
#include "nsString.h"
#include "prtime.h"

namespace mozilla {
namespace net {

// values for mCookiesLifetimePolicy
// 0 == accept normally
// 1 == ask before accepting, no more supported, treated like ACCEPT_NORMALLY
//      (Bug 606655).
// 2 == downgrade to session
// 3 == limit lifetime to N days
static const uint32_t ACCEPT_NORMALLY = 0;
static const uint32_t ACCEPT_SESSION = 2;
static const uint32_t ACCEPT_FOR_N_DAYS = 3;

static const bool kDefaultPolicy = true;
static const char kCookiesLifetimePolicy[] = "network.cookie.lifetimePolicy";
static const char kCookiesLifetimeDays[] = "network.cookie.lifetime.days";

static const char kCookiesPrefsMigrated[] = "network.cookie.prefsMigrated";
// obsolete pref names for migration
static const char kCookiesLifetimeEnabled[] = "network.cookie.lifetime.enabled";
static const char kCookiesLifetimeBehavior[] =
    "network.cookie.lifetime.behavior";

static const char kPermissionType[] = "cookie";

NS_IMPL_ADDREF(CookiePermission)
NS_IMPL_RELEASE(CookiePermission)

NS_INTERFACE_MAP_BEGIN(CookiePermission)
  NS_INTERFACE_MAP_ENTRY(nsICookiePermission)
  // nsICookiePermission153 only has constants, so the nsICookiePermission
  // pointer answers for it.
  if (aIID.Equals(NS_GET_IID(nsICookiePermission153))) {
    foundInterface = static_cast<nsICookiePermission*>(this);
  } else
  NS_INTERFACE_MAP_ENTRY(nsIObserver)
  NS_INTERFACE_MAP_ENTRY_AMBIGUOUS(nsISupports, nsICookiePermission)
NS_INTERFACE_MAP_END

bool CookiePermission::Init() {
  // Initialize nsIPermissionManager and fetch relevant prefs. This is only
  // required for some methods on nsICookiePermission, so it should be done
  // lazily.
  nsresult rv;
  mPermMgr = do_GetService(NS_PERMISSIONMANAGER_CONTRACTID, &rv);
  if (NS_FAILED(rv)) return false;
  mThirdPartyUtil = do_GetService(THIRDPARTYUTIL_CONTRACTID, &rv);
  if (NS_FAILED(rv)) return false;

  // failure to access the pref service is non-fatal...
  Preferences::AddStrongObserver(this, kCookiesLifetimePolicy);
  Preferences::AddStrongObserver(this, kCookiesLifetimeDays);
  PrefChanged(nullptr);

  // migration code for original cookie prefs
  bool migrated;
  rv = Preferences::GetBool(kCookiesPrefsMigrated, &migrated);
  if (NS_FAILED(rv) || !migrated) {
    bool lifetimeEnabled = Preferences::GetBool(kCookiesLifetimeEnabled, false);

    // if they're limiting lifetime, use the appropriate limited lifetime pref
    if (lifetimeEnabled) {
      int32_t lifetimeBehavior =
          Preferences::GetInt(kCookiesLifetimeBehavior, 0);
      if (lifetimeBehavior) {
        Preferences::SetInt(kCookiesLifetimePolicy, ACCEPT_FOR_N_DAYS);
      } else {
        Preferences::SetInt(kCookiesLifetimePolicy, ACCEPT_SESSION);
      }
    }
    Preferences::SetBool(kCookiesPrefsMigrated, true);
  }

  return true;
}

void CookiePermission::PrefChanged(const char* aPref) {
  int32_t val;

#define PREF_CHANGED(_P) (!aPref || !strcmp(aPref, _P))

  if (PREF_CHANGED(kCookiesLifetimePolicy) &&
      NS_SUCCEEDED(Preferences::GetInt(kCookiesLifetimePolicy, &val))) {
    if (val != static_cast<int32_t>(ACCEPT_SESSION) &&
        val != static_cast<int32_t>(ACCEPT_FOR_N_DAYS)) {
      val = ACCEPT_NORMALLY;
    }
    mCookiesLifetimePolicy = val;
  }

  if (PREF_CHANGED(kCookiesLifetimeDays) &&
      NS_SUCCEEDED(Preferences::GetInt(kCookiesLifetimeDays, &val))) {
    // save cookie lifetime in seconds instead of days
    mCookiesLifetimeSec = (int64_t)val * 24 * 60 * 60;
  }

#undef PREF_CHANGED
}

NS_IMETHODIMP
CookiePermission::SetAccess(nsIURI* aURI, nsCookieAccess aAccess) {
  // Lazily initialize ourselves
  if (!EnsureInitialized()) return NS_ERROR_UNEXPECTED;

  //
  // NOTE: nsCookieAccess values conveniently match up with
  //       the permission codes used by nsIPermissionManager.
  //       this is nice because it avoids conversion code.
  //
  return mPermMgr->Add(aURI, kPermissionType, aAccess,
                       nsIPermissionManager::EXPIRE_NEVER, 0);
}

NS_IMETHODIMP
CookiePermission::CanAccess(nsIURI* aURI, nsIChannel* aChannel,
                            nsCookieAccess* aResult) {
  // Check this protocol doesn't allow cookies
  bool hasFlags;
  nsresult rv = NS_URIChainHasFlags(
      aURI, nsIProtocolHandler153::URI_FORBIDS_COOKIE_ACCESS, &hasFlags);
  if (NS_FAILED(rv) || hasFlags) {
    *aResult = nsICookiePermission::ACCESS_DENY;
    return NS_OK;
  }

  // Lazily initialize ourselves
  if (!EnsureInitialized()) return NS_ERROR_UNEXPECTED;

  // finally, check with permission manager...
  rv = mPermMgr->TestPermission(aURI, kPermissionType, (uint32_t*)aResult);
  if (NS_SUCCEEDED(rv)) {
    if (*aResult == nsICookiePermission::ACCESS_SESSION) {
      *aResult = nsICookiePermission::ACCESS_ALLOW;
    }
  }

  return rv;
}

NS_IMETHODIMP
CookiePermission::CanSetCookie(nsIURI* aURI, nsIChannel* aChannel,
                               nsICookie2* aCookie, bool* aIsSession,
                               int64_t* aExpiry, bool* aResult) {
  NS_ASSERTION(aURI, "null uri");

  *aResult = kDefaultPolicy;

  // Lazily initialize ourselves
  if (!EnsureInitialized()) return NS_ERROR_UNEXPECTED;

  uint32_t perm;
  mPermMgr->TestPermission(aURI, kPermissionType, &perm);
  bool isThirdParty = false;
  switch (perm) {
    case nsICookiePermission::ACCESS_SESSION:
      *aIsSession = true;
      [[fallthrough]];

    case nsICookiePermission::ACCESS_ALLOW:
      *aResult = true;
      break;

    case nsICookiePermission::ACCESS_DENY:
      *aResult = false;
      break;

    case nsICookiePermission::ACCESS_ALLOW_FIRST_PARTY_ONLY:
      mThirdPartyUtil->IsThirdPartyChannel(aChannel, aURI, &isThirdParty);
      // If it's third party, we can't set the cookie
      if (isThirdParty) *aResult = false;
      break;

    case nsICookiePermission::ACCESS_LIMIT_THIRD_PARTY:
      mThirdPartyUtil->IsThirdPartyChannel(aChannel, aURI, &isThirdParty);
      // If it's third party, check whether cookies are already set
      if (isThirdParty) {
        nsresult rv;
        nsCOMPtr<nsICookieManager153> cookieManager =
            do_GetService(NS_COOKIEMANAGER_CONTRACTID, &rv);
        if (NS_FAILED(rv)) {
          *aResult = false;
          break;
        }
        uint32_t priorCookieCount = 0;
        nsAutoCString hostFromURI;
        aURI->GetHost(hostFromURI);
        OriginAttributes attrs;
        cookieManager->CountCookiesFromHostNative(hostFromURI, &attrs,
                                                  &priorCookieCount);
        *aResult = priorCookieCount != 0;
      }
      break;

    default:
      // the permission manager has nothing to say about this cookie -
      // so, we apply the default prefs to it.
      NS_ASSERTION(perm == nsIPermissionManager::UNKNOWN_ACTION,
                   "unknown permission");

      // now we need to figure out what type of accept policy we're dealing
      // with if we accept cookies normally, just bail and return
      if (mCookiesLifetimePolicy == ACCEPT_NORMALLY) {
        *aResult = true;
        return NS_OK;
      }

      // declare this here since it'll be used in all of the remaining cases
      int64_t currentTime = PR_Now() / PR_USEC_PER_SEC;
      int64_t delta = *aExpiry - currentTime;

      // We are accepting the cookie, but,
      // if it's not a session cookie, we may have to limit its lifetime.
      if (!*aIsSession && delta > 0) {
        if (mCookiesLifetimePolicy == ACCEPT_SESSION) {
          // limit lifetime to session
          *aIsSession = true;
        } else if (delta > mCookiesLifetimeSec) {
          // limit lifetime to specified time
          *aExpiry = currentTime + mCookiesLifetimeSec;
        }
      }
  }

  return NS_OK;
}

NS_IMETHODIMP
CookiePermission::Observe(nsISupports* aSubject, const char* aTopic,
                          const char16_t* aData) {
  NS_ASSERTION(!nsCRT::strcmp(NS_PREFBRANCH_PREFCHANGE_TOPIC_ID, aTopic),
               "unexpected topic - we only deal with pref changes!");

  PrefChanged(NS_LossyConvertUTF16toASCII(aData).get());
  return NS_OK;
}

}  // namespace net
}  // namespace mozilla
