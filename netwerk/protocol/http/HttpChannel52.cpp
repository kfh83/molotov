/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "mozilla/net/HttpChannel52.h"

#include "mozilla/dom/ReferrerInfo.h"
#include "mozilla/dom/RequestBinding.h"
#include "mozilla/net/CacheControlParser.h"
#include "nsIAsyncInputStream.h"
#include "nsIAsyncOutputStream.h"
#include "nsISocketTransport.h"
#include "nsIXPConnect.h"
#include "nsProxyRelease.h"

namespace {

// 52 numbered referrer policies from 0 (no-referrer-when-downgrade) to 7
// (strict-origin-when-cross-origin), in the order nsIReferrerInfo numbers
// them from 1; 52's "unset" is 153's empty policy.
constexpr uint32_t kReferrerPolicyUnset52 = UINT32_MAX;

uint32_t ReferrerPolicyTo52(mozilla::dom::ReferrerPolicy aPolicy) {
  using mozilla::dom::ReferrerPolicy;
  switch (aPolicy) {
    case ReferrerPolicy::No_referrer:
      return nsIHttpChannel::REFERRER_POLICY_NO_REFERRER;
    case ReferrerPolicy::Origin:
      return nsIHttpChannel::REFERRER_POLICY_ORIGIN;
    case ReferrerPolicy::Origin_when_cross_origin:
      return nsIHttpChannel::REFERRER_POLICY_ORIGIN_WHEN_XORIGIN;
    case ReferrerPolicy::Unsafe_url:
      return nsIHttpChannel::REFERRER_POLICY_UNSAFE_URL;
    case ReferrerPolicy::Same_origin:
      return nsIHttpChannel::REFERRER_POLICY_SAME_ORIGIN;
    case ReferrerPolicy::Strict_origin:
      return nsIHttpChannel::REFERRER_POLICY_STRICT_ORIGIN;
    case ReferrerPolicy::Strict_origin_when_cross_origin:
      return nsIHttpChannel::REFERRER_POLICY_STRICT_ORIGIN_WHEN_XORIGIN;
    case ReferrerPolicy::_empty:
    case ReferrerPolicy::No_referrer_when_downgrade:
    default:
      return nsIHttpChannel::REFERRER_POLICY_NO_REFERRER_WHEN_DOWNGRADE;
  }
}

bool ReferrerPolicyFrom52(uint32_t aPolicy,
                          nsIReferrerInfo::ReferrerPolicyIDL* aResult) {
  if (aPolicy == kReferrerPolicyUnset52) {
    *aResult = nsIReferrerInfo::EMPTY;
    return true;
  }
  if (aPolicy > nsIHttpChannel::REFERRER_POLICY_STRICT_ORIGIN_WHEN_XORIGIN) {
    return false;
  }
  *aResult = static_cast<nsIReferrerInfo::ReferrerPolicyIDL>(aPolicy + 1);
  return true;
}

nsresult SetReferrerInfo52(nsIHttpChannel153* aChannel, nsIURI* aReferrer,
                           nsIReferrerInfo::ReferrerPolicyIDL aPolicy) {
  RefPtr<mozilla::dom::ReferrerInfo> referrerInfo =
      new mozilla::dom::ReferrerInfo();
  nsresult rv = referrerInfo->Init(aPolicy, true, aReferrer);
  NS_ENSURE_SUCCESS(rv, rv);
  return aChannel->SetReferrerInfo(referrerInfo);
}

// A 52 (script) upgrade listener seen through the 153 interface. It forwards
// nsIXPConnectWrappedJS queries so the connection manager calls it on the
// main thread, as it does for script listeners.
class UpgradeListener52 final : public nsIHttpUpgradeListener153 {
 public:
  NS_DECL_THREADSAFE_ISUPPORTS
  NS_DECL_NSIHTTPUPGRADELISTENER153

  explicit UpgradeListener52(nsIHttpUpgradeListener* aListener)
      : mListener(new nsMainThreadPtrHolder<nsIHttpUpgradeListener>(
            "UpgradeListener52::mListener", aListener)) {}

 private:
  ~UpgradeListener52() = default;

  nsMainThreadPtrHandle<nsIHttpUpgradeListener> mListener;
};

NS_IMPL_ADDREF(UpgradeListener52)
NS_IMPL_RELEASE(UpgradeListener52)

NS_INTERFACE_MAP_BEGIN(UpgradeListener52)
  NS_INTERFACE_MAP_ENTRY(nsIHttpUpgradeListener153)
  NS_INTERFACE_MAP_ENTRY(nsISupports)
  if (aIID.Equals(NS_GET_IID(nsIXPConnectWrappedJS)) && NS_IsMainThread()) {
    return mListener->QueryInterface(aIID, aInstancePtr);
  } else
NS_INTERFACE_MAP_END

NS_IMETHODIMP
UpgradeListener52::OnTransportAvailable(nsISocketTransport153* aTransport,
                                        nsIAsyncInputStream* aSocketIn,
                                        nsIAsyncOutputStream* aSocketOut) {
  nsCOMPtr<nsISocketTransport> transport = do_QueryInterface(aTransport);
  return mListener->OnTransportAvailable(transport, aSocketIn, aSocketOut);
}

// 52 listeners have no failure callback; the upgrade just never completes.
NS_IMETHODIMP
UpgradeListener52::OnUpgradeFailed(nsresult aErrorCode) { return NS_OK; }

NS_IMETHODIMP
UpgradeListener52::OnWebSocketConnectionAvailable(
    mozilla::net::WebSocketConnectionBase* aConnection) {
  return NS_ERROR_NOT_IMPLEMENTED;
}

}  // namespace

already_AddRefed<nsIHttpUpgradeListener153> NS_HttpUpgradeListener153(
    nsIHttpUpgradeListener* aListener) {
  if (!aListener) {
    return nullptr;
  }
  nsCOMPtr<nsIHttpUpgradeListener153> listener = do_QueryInterface(aListener);
  if (!listener) {
    listener = new UpgradeListener52(aListener);
  }
  return listener.forget();
}

namespace mozilla::net {

nsresult GetReferrer52(nsIHttpChannel153* aChannel, nsIURI** aReferrer) {
  NS_ENSURE_ARG_POINTER(aReferrer);
  *aReferrer = nullptr;
  nsCOMPtr<nsIReferrerInfo> referrerInfo = aChannel->GetReferrerInfo();
  if (referrerInfo) {
    // 52 kept the referrer after the policy was applied.
    *aReferrer = referrerInfo->GetComputedReferrer().take();
  }
  return NS_OK;
}

nsresult SetReferrer52(nsIHttpChannel153* aChannel, nsIURI* aReferrer) {
  nsIReferrerInfo::ReferrerPolicyIDL policy = nsIReferrerInfo::EMPTY;
  nsCOMPtr<nsIReferrerInfo> referrerInfo = aChannel->GetReferrerInfo();
  if (referrerInfo) {
    uint32_t policy52 = ReferrerPolicyTo52(referrerInfo->ReferrerPolicy());
    MOZ_ALWAYS_TRUE(ReferrerPolicyFrom52(policy52, &policy));
  }
  return SetReferrerInfo52(aChannel, aReferrer, policy);
}

nsresult GetReferrerPolicy52(nsIHttpChannel153* aChannel, uint32_t* aPolicy) {
  NS_ENSURE_ARG_POINTER(aPolicy);
  nsCOMPtr<nsIReferrerInfo> referrerInfo = aChannel->GetReferrerInfo();
  *aPolicy = ReferrerPolicyTo52(referrerInfo ? referrerInfo->ReferrerPolicy()
                                             : dom::ReferrerPolicy::_empty);
  return NS_OK;
}

nsresult SetReferrerWithPolicy52(nsIHttpChannel153* aChannel,
                                 nsIURI* aReferrer, uint32_t aPolicy) {
  nsIReferrerInfo::ReferrerPolicyIDL policy;
  if (!ReferrerPolicyFrom52(aPolicy, &policy)) {
    return NS_ERROR_INVALID_ARG;
  }
  return SetReferrerInfo52(aChannel, aReferrer, policy);
}

nsresult IsPrivateResponse52(nsIHttpChannel153* aChannel, bool* aResult) {
  NS_ENSURE_ARG_POINTER(aResult);
  uint32_t status;
  nsresult rv = aChannel->GetResponseStatus(&status);
  NS_ENSURE_SUCCESS(rv, rv);
  nsAutoCString cacheControl;
  if (NS_FAILED(aChannel->GetResponseHeader("Cache-Control"_ns,
                                            cacheControl))) {
    *aResult = false;
    return NS_OK;
  }
  CacheControlParser parser(cacheControl);
  *aResult = parser.Private();
  return NS_OK;
}

// 52 identified request contexts by nsID, 153 by a 64-bit number; the number
// is carried in the first two fields.
nsresult GetRequestContextID52(nsIHttpChannel153* aChannel, nsID* aID) {
  NS_ENSURE_ARG_POINTER(aID);
  uint64_t id;
  nsresult rv = aChannel->GetRequestContextID(&id);
  NS_ENSURE_SUCCESS(rv, rv);
  *aID = {};
  aID->m0 = static_cast<uint32_t>(id >> 32);
  aID->m1 = static_cast<uint16_t>(id >> 16);
  aID->m2 = static_cast<uint16_t>(id);
  return NS_OK;
}

nsresult SetRequestContextID52(nsIHttpChannel153* aChannel, const nsID& aID) {
  uint64_t id = (uint64_t(aID.m0) << 32) | (uint64_t(aID.m1) << 16) | aID.m2;
  return aChannel->SetRequestContextID(id);
}

// 52 channel IDs were strings; 153 ones are numbers, given in decimal.
nsresult GetChannelId52(nsIHttpChannel153* aChannel, nsACString& aId) {
  uint64_t id;
  nsresult rv = aChannel->GetChannelId(&id);
  NS_ENSURE_SUCCESS(rv, rv);
  aId.Truncate();
  aId.AppendInt(id);
  return NS_OK;
}

nsresult SetChannelId52(nsIHttpChannel153* aChannel, const nsACString& aId) {
  nsresult rv;
  int64_t id = PromiseFlatCString(aId).ToInteger64(&rv);
  if (NS_FAILED(rv) || id < 0) {
    return NS_ERROR_INVALID_ARG;
  }
  return aChannel->SetChannelId(static_cast<uint64_t>(id));
}

nsresult HTTPUpgrade52(nsIHttpChannelInternal153* aChannel,
                       const nsACString& aProtocolName,
                       nsIHttpUpgradeListener* aListener) {
  NS_ENSURE_ARG_POINTER(aListener);
  nsCOMPtr<nsIHttpUpgradeListener153> listener =
      NS_HttpUpgradeListener153(aListener);
  return aChannel->HTTPUpgrade(aProtocolName, listener);
}

// The 52 CORS_MODE_* numbers match RequestMode's order.
nsresult GetCorsMode52(nsIHttpChannelInternal153* aChannel, uint32_t* aMode) {
  NS_ENSURE_ARG_POINTER(aMode);
  dom::RequestMode mode;
  nsresult rv = aChannel->GetRequestMode(&mode);
  NS_ENSURE_SUCCESS(rv, rv);
  *aMode = static_cast<uint32_t>(mode);
  return NS_OK;
}

nsresult SetCorsMode52(nsIHttpChannelInternal153* aChannel, uint32_t aMode) {
  if (aMode > nsIHttpChannelInternal::CORS_MODE_NAVIGATE) {
    return NS_ERROR_INVALID_ARG;
  }
  return aChannel->SetRequestMode(static_cast<dom::RequestMode>(aMode));
}

}  // namespace mozilla::net
