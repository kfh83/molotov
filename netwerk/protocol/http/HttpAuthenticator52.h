/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef mozilla_net_HttpAuthenticator52_h
#define mozilla_net_HttpAuthenticator52_h

#include "nsIHttpAuthenticator.h"

class nsICancelable;
class nsIHttpAuthenticableChannel;
class nsIHttpAuthenticatorCallback;

namespace mozilla::net {

// The 52 nsIHttpAuthenticator members, implemented over the 153 ones.
nsresult ChallengeReceived52(nsIHttpAuthenticator153* aAuth,
                             nsIHttpAuthenticableChannel* aChannel,
                             const char* aChallenge, bool aProxyAuth,
                             nsISupports** aSessionState,
                             nsISupports** aContinuationState,
                             bool* aInvalidatesIdentity);

nsresult GenerateCredentialsAsync52(
    nsIHttpAuthenticator153* aAuth, nsIHttpAuthenticableChannel* aChannel,
    nsIHttpAuthenticatorCallback* aCallback, const char* aChallenge,
    bool aProxyAuth, const char16_t* aDomain, const char16_t* aUser,
    const char16_t* aPassword, nsISupports* aSessionState,
    nsISupports* aContinuationState, nsICancelable** aCancel);

nsresult GenerateCredentials52(nsIHttpAuthenticator153* aAuth,
                               nsIHttpAuthenticableChannel* aChannel,
                               const char* aChallenge, bool aProxyAuth,
                               const char16_t* aDomain, const char16_t* aUser,
                               const char16_t* aPassword,
                               nsISupports** aSessionState,
                               nsISupports** aContinuationState,
                               uint32_t* aFlags, char** aCreds);

}  // namespace mozilla::net

// The 52 nsIHttpAuthenticator members of a class implementing
// nsIHttpAuthenticator153; authFlags serves both interfaces.
#define NS_DECL_NSIHTTPAUTHENTICATOR_52_ADAPTER                              \
  NS_IMETHOD ChallengeReceived(                                              \
      nsIHttpAuthenticableChannel* aChannel, const char* aChallenge,         \
      bool aProxyAuth, nsISupports** aSessionState,                          \
      nsISupports** aContinuationState, bool* aInvalidatesIdentity)          \
      override {                                                             \
    return mozilla::net::ChallengeReceived52(                                \
        this, aChannel, aChallenge, aProxyAuth, aSessionState,               \
        aContinuationState, aInvalidatesIdentity);                           \
  }                                                                          \
  NS_IMETHOD GenerateCredentialsAsync(                                       \
      nsIHttpAuthenticableChannel* aChannel,                                 \
      nsIHttpAuthenticatorCallback* aCallback, const char* aChallenge,       \
      bool aProxyAuth, const char16_t* aDomain, const char16_t* aUser,       \
      const char16_t* aPassword, nsISupports* aSessionState,                 \
      nsISupports* aContinuationState, nsICancelable** aCancel) override {   \
    return mozilla::net::GenerateCredentialsAsync52(                         \
        this, aChannel, aCallback, aChallenge, aProxyAuth, aDomain, aUser,   \
        aPassword, aSessionState, aContinuationState, aCancel);              \
  }                                                                          \
  NS_IMETHOD GenerateCredentials(                                            \
      nsIHttpAuthenticableChannel* aChannel, const char* aChallenge,         \
      bool aProxyAuth, const char16_t* aDomain, const char16_t* aUser,       \
      const char16_t* aPassword, nsISupports** aSessionState,                \
      nsISupports** aContinuationState, uint32_t* aFlags, char** aCreds)     \
      override {                                                             \
    return mozilla::net::GenerateCredentials52(                              \
        this, aChannel, aChallenge, aProxyAuth, aDomain, aUser, aPassword,   \
        aSessionState, aContinuationState, aFlags, aCreds);                  \
  }

#endif  // mozilla_net_HttpAuthenticator52_h
