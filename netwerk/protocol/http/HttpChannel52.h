/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef mozilla_net_HttpChannel52_h
#define mozilla_net_HttpChannel52_h

#include "nsIHttpChannel.h"
#include "nsIHttpChannelInternal.h"
#include "nsISocketTransport.h"
#include "nsTArray.h"
#include "nsString.h"

namespace mozilla::net {

// The 52 nsIHttpChannel members, implemented over the 153 ones.
nsresult GetReferrer52(nsIHttpChannel153* aChannel, nsIURI** aReferrer);
nsresult SetReferrer52(nsIHttpChannel153* aChannel, nsIURI* aReferrer);
nsresult GetReferrerPolicy52(nsIHttpChannel153* aChannel, uint32_t* aPolicy);
nsresult SetReferrerWithPolicy52(nsIHttpChannel153* aChannel,
                                 nsIURI* aReferrer, uint32_t aPolicy);
nsresult IsPrivateResponse52(nsIHttpChannel153* aChannel, bool* aResult);
nsresult GetRequestContextID52(nsIHttpChannel153* aChannel, nsID* aID);
nsresult SetRequestContextID52(nsIHttpChannel153* aChannel, const nsID& aID);
nsresult GetChannelId52(nsIHttpChannel153* aChannel, nsACString& aId);
nsresult SetChannelId52(nsIHttpChannel153* aChannel, const nsACString& aId);

// The 52 nsIHttpChannelInternal members, implemented over the 153 ones.
nsresult HTTPUpgrade52(nsIHttpChannelInternal153* aChannel,
                       const nsACString& aProtocolName,
                       nsIHttpUpgradeListener* aListener);
nsresult GetCorsMode52(nsIHttpChannelInternal153* aChannel, uint32_t* aMode);
nsresult SetCorsMode52(nsIHttpChannelInternal153* aChannel, uint32_t aMode);

}  // namespace mozilla::net

// The 153 view of a 52 upgrade listener: a QI for native listeners, a wrapper
// for script ones (which have no failure or socket process callbacks).
already_AddRefed<nsIHttpUpgradeListener153> NS_HttpUpgradeListener153(
    nsIHttpUpgradeListener* aListener);

// The 52 nsIHttpUpgradeListener member of a class implementing
// nsIHttpUpgradeListener153: every native socket transport implements both
// transport twins.
#define NS_DECL_NSIHTTPUPGRADELISTENER_52_ADAPTER                             \
  NS_IMETHOD OnTransportAvailable(nsISocketTransport* aTransport,             \
                                  nsIAsyncInputStream* aSocketIn,             \
                                  nsIAsyncOutputStream* aSocketOut)           \
      override {                                                              \
    nsCOMPtr<nsISocketTransport153> transport = do_QueryInterface(aTransport); \
    if (aTransport && !transport) {                                           \
      return NS_ERROR_NO_INTERFACE;                                           \
    }                                                                         \
    return static_cast<nsIHttpUpgradeListener153*>(this)                      \
        ->OnTransportAvailable(transport, aSocketIn, aSocketOut);             \
  }

// The 52 nsIHttpChannel members of a class implementing nsIHttpChannel153.
// 52 pipelining no longer exists: allowPipelining reads false and ignores
// writes.
#define NS_DECL_NSIHTTPCHANNEL_52_ADAPTER                                     \
  NS_IMETHOD GetReferrer(nsIURI** aReferrer) override {                       \
    return mozilla::net::GetReferrer52(this, aReferrer);                      \
  }                                                                           \
  NS_IMETHOD SetReferrer(nsIURI* aReferrer) override {                        \
    return mozilla::net::SetReferrer52(this, aReferrer);                      \
  }                                                                           \
  NS_IMETHOD GetReferrerPolicy(uint32_t* aReferrerPolicy) override {          \
    return mozilla::net::GetReferrerPolicy52(this, aReferrerPolicy);          \
  }                                                                           \
  NS_IMETHOD SetReferrerWithPolicy(nsIURI* aReferrer, uint32_t aPolicy)       \
      override {                                                              \
    return mozilla::net::SetReferrerWithPolicy52(this, aReferrer, aPolicy);   \
  }                                                                           \
  NS_IMETHOD GetAllowPipelining(bool* aAllowPipelining) override {            \
    NS_ENSURE_ARG_POINTER(aAllowPipelining);                                  \
    *aAllowPipelining = false;                                                \
    return NS_OK;                                                             \
  }                                                                           \
  NS_IMETHOD SetAllowPipelining(bool) override { return NS_OK; }              \
  NS_IMETHOD IsPrivateResponse(bool* aResult) override {                      \
    return mozilla::net::IsPrivateResponse52(this, aResult);                  \
  }                                                                           \
  NS_IMETHOD GetRequestContextID(nsID* aID) override {                        \
    return mozilla::net::GetRequestContextID52(this, aID);                    \
  }                                                                           \
  NS_IMETHOD SetRequestContextID(const nsID aID) override {                   \
    return mozilla::net::SetRequestContextID52(this, aID);                    \
  }                                                                           \
  NS_IMETHOD GetChannelId(nsACString& aId) override {                         \
    return mozilla::net::GetChannelId52(this, aId);                           \
  }                                                                           \
  NS_IMETHOD SetChannelId(const nsACString& aId) override {                   \
    return mozilla::net::SetChannelId52(this, aId);                           \
  }

// The 52 nsIHttpChannelInternal members of a class implementing
// nsIHttpChannelInternal153. GetApiRedirectToURI needs channel state: each
// class defines it. Application cache fallback, service worker interception
// by ID, the network interface ID and integrity metadata are gone in 153.
#define NS_DECL_NSIHTTPCHANNELINTERNAL_52_ADAPTER                             \
  NS_IMETHOD SetCookie(const char* aCookieHeader) override {                  \
    nsTArray<nsCString> headers;                                              \
    headers.AppendElement(nsDependentCString(aCookieHeader));                 \
    return SetCookieHeaders(headers);                                         \
  }                                                                           \
  NS_IMETHOD SetupFallbackChannel(const char*) override {                     \
    return NS_ERROR_NOT_IMPLEMENTED;                                          \
  }                                                                           \
  NS_IMETHOD HTTPUpgrade(const nsACString& aProtocolName,                     \
                         nsIHttpUpgradeListener* aListener) override {        \
    return mozilla::net::HTTPUpgrade52(this, aProtocolName, aListener);       \
  }                                                                           \
  NS_IMETHOD GetApiRedirectToURI(nsIURI** aApiRedirectToURI) override;        \
  NS_IMETHOD ForceIntercepted(uint64_t) override {                            \
    return NS_ERROR_NOT_IMPLEMENTED;                                          \
  }                                                                           \
  NS_IMETHOD GetResponseSynthesized(bool* aResponseSynthesized) override {    \
    NS_ENSURE_ARG_POINTER(aResponseSynthesized);                              \
    *aResponseSynthesized = false;                                            \
    return NS_OK;                                                             \
  }                                                                           \
  NS_IMETHOD GetCorsMode(uint32_t* aCorsMode) override {                      \
    return mozilla::net::GetCorsMode52(this, aCorsMode);                      \
  }                                                                           \
  NS_IMETHOD SetCorsMode(uint32_t aCorsMode) override {                       \
    return mozilla::net::SetCorsMode52(this, aCorsMode);                      \
  }                                                                           \
  NS_IMETHOD GetNetworkInterfaceId(nsACString& aNetworkInterfaceId)           \
      override {                                                              \
    aNetworkInterfaceId.Truncate();                                           \
    return NS_OK;                                                             \
  }                                                                           \
  NS_IMETHOD SetNetworkInterfaceId(const nsACString&) override {              \
    return NS_OK;                                                             \
  }                                                                           \
  void SetCorsPreflightParameters(const nsTArray<nsCString>& aUnsafeHeaders)  \
      override {                                                              \
    SetCorsPreflightParameters(aUnsafeHeaders, false, false);                 \
  }                                                                           \
  NS_IMETHOD GetIntegrityMetadata(nsAString& aIntegrityMetadata) override {   \
    aIntegrityMetadata.Truncate();                                            \
    return NS_OK;                                                             \
  }                                                                           \
  NS_IMETHOD SetIntegrityMetadata(const nsAString&) override {                \
    return NS_OK;                                                             \
  }                                                                           \
  mozilla::net::nsHttpChannel* QueryHttpChannelImpl() override {              \
    return nullptr;                                                           \
  }

#endif  // mozilla_net_HttpChannel52_h
