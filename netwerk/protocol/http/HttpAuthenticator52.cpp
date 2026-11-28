/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "mozilla/net/HttpAuthenticator52.h"

#include "nsCOMPtr.h"
#include "nsICancelable.h"
#include "nsIHttpAuthenticableChannel.h"
#include "nsIHttpAuthenticatorCallback.h"
#include "nsString.h"

namespace mozilla::net {

namespace {

// Hands credentials generated through the 153 interface to a 52 callback.
class AuthenticatorCallback52 final : public nsIHttpAuthenticatorCallback153 {
 public:
  NS_DECL_THREADSAFE_ISUPPORTS

  explicit AuthenticatorCallback52(nsIHttpAuthenticatorCallback* aCallback)
      : mCallback(aCallback) {}

  NS_IMETHOD OnCredsGenerated(const nsACString& aCreds, uint32_t aFlags,
                              nsresult aResult, nsISupports* aSessionState,
                              nsISupports* aContinuationState) override {
    return mCallback->OnCredsGenerated(PromiseFlatCString(aCreds).get(),
                                       aFlags, aResult, aSessionState,
                                       aContinuationState);
  }

 private:
  ~AuthenticatorCallback52() = default;

  nsCOMPtr<nsIHttpAuthenticatorCallback> mCallback;
};

NS_IMPL_ISUPPORTS(AuthenticatorCallback52, nsIHttpAuthenticatorCallback153)

nsDependentCString CStringOrEmpty(const char* aStr) {
  return aStr ? nsDependentCString(aStr) : nsDependentCString("");
}

nsDependentString StringOrEmpty(const char16_t* aStr) {
  return aStr ? nsDependentString(aStr) : nsDependentString(u"");
}

}  // namespace

nsresult ChallengeReceived52(nsIHttpAuthenticator153* aAuth,
                             nsIHttpAuthenticableChannel* aChannel,
                             const char* aChallenge, bool aProxyAuth,
                             nsISupports** aSessionState,
                             nsISupports** aContinuationState,
                             bool* aInvalidatesIdentity) {
  return aAuth->ChallengeReceived(aChannel, CStringOrEmpty(aChallenge),
                                  aProxyAuth, aSessionState,
                                  aContinuationState, aInvalidatesIdentity);
}

nsresult GenerateCredentialsAsync52(
    nsIHttpAuthenticator153* aAuth, nsIHttpAuthenticableChannel* aChannel,
    nsIHttpAuthenticatorCallback* aCallback, const char* aChallenge,
    bool aProxyAuth, const char16_t* aDomain, const char16_t* aUser,
    const char16_t* aPassword, nsISupports* aSessionState,
    nsISupports* aContinuationState, nsICancelable** aCancel) {
  NS_ENSURE_ARG_POINTER(aCallback);
  RefPtr<AuthenticatorCallback52> callback =
      new AuthenticatorCallback52(aCallback);
  return aAuth->GenerateCredentialsAsync(
      aChannel, callback, CStringOrEmpty(aChallenge), aProxyAuth,
      StringOrEmpty(aDomain), StringOrEmpty(aUser), StringOrEmpty(aPassword),
      aSessionState, aContinuationState, aCancel);
}

nsresult GenerateCredentials52(nsIHttpAuthenticator153* aAuth,
                               nsIHttpAuthenticableChannel* aChannel,
                               const char* aChallenge, bool aProxyAuth,
                               const char16_t* aDomain, const char16_t* aUser,
                               const char16_t* aPassword,
                               nsISupports** aSessionState,
                               nsISupports** aContinuationState,
                               uint32_t* aFlags, char** aCreds) {
  NS_ENSURE_ARG_POINTER(aCreds);
  nsAutoCString creds;
  nsresult rv = aAuth->GenerateCredentials(
      aChannel, CStringOrEmpty(aChallenge), aProxyAuth, StringOrEmpty(aDomain),
      StringOrEmpty(aUser), StringOrEmpty(aPassword), aSessionState,
      aContinuationState, aFlags, creds);
  if (NS_FAILED(rv)) {
    return rv;
  }
  *aCreds = ToNewCString(creds);
  return NS_OK;
}

}  // namespace mozilla::net
