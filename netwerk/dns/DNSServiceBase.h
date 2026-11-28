/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef mozilla_net_DNSServiceBase_h
#define mozilla_net_DNSServiceBase_h

#include "mozilla/Atomics.h"
#include "mozilla/net/rust_helper.h"
#include "nsIObserver.h"
#include "nsIDNSService.h"
#include "nsString.h"

// The 52 nsIDNSService members that nsIDNSService153 does not share
// (getDNSCacheEntries and myHostName serve both).
#define NS_DECL_NSIDNSSERVICE52_ADAPTERS                                    \
  NS_IMETHOD AsyncResolve(const nsACString& aHostName, uint32_t aFlags,     \
                          nsIDNSListener* aListener,                        \
                          nsIEventTarget* aListenerTarget,                  \
                          nsICancelable** _retval) override;                \
  NS_IMETHOD CancelAsyncResolve(const nsACString& aHostName,                \
                                uint32_t aFlags, nsIDNSListener* aListener, \
                                nsresult aReason) override;                 \
  NS_IMETHOD Resolve(const nsACString& aHostName, uint32_t aFlags,          \
                     nsIDNSRecord** _retval) override;                      \
  NS_IMETHOD AsyncResolveExtended(                                          \
      const nsACString& aHostName, uint32_t aFlags,                         \
      const nsACString& aNetworkInterface, nsIDNSListener* aListener,       \
      nsIEventTarget* aListenerTarget, nsICancelable** _retval) override;   \
  NS_IMETHOD CancelAsyncResolveExtended(                                    \
      const nsACString& aHostName, uint32_t aFlags,                         \
      const nsACString& aNetworkInterface, nsIDNSListener* aListener,       \
      nsresult aReason) override;

class nsIPrefBranch;

namespace mozilla::net {

class DNSServiceBase : public nsIObserver {
 public:
  NS_DECL_THREADSAFE_ISUPPORTS

  DNSServiceBase() = default;

  static void DoReadEtcHostsFile(ParsingCallback aCallback);

 protected:
  virtual ~DNSServiceBase() = default;
  void AddPrefObserver(nsIPrefBranch* aPrefs);
  virtual void ReadPrefs(const char* aName);
  bool DNSForbiddenByActiveProxy(const nsACString& aHostname, uint32_t aFlags);

  // 52 defined the RESOLVE_ flags up to bit 8, with the values 153 kept.
  static nsIDNSService153::DNSFlags DNSFlagsFrom52(uint32_t aFlags) {
    return static_cast<nsIDNSService153::DNSFlags>(aFlags & ((1 << 9) - 1));
  }

  mozilla::Atomic<bool, mozilla::Relaxed> mDisablePrefetch{false};

  mozilla::Atomic<uint32_t, mozilla::Relaxed> mSocksProxyVersion{0};
};

}  // namespace mozilla::net

#endif  // mozilla_net_DNSServiceBase_h
