/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef MockHttpAuth_h_
#define MockHttpAuth_h_

#include "mozilla/net/HttpAuthenticator52.h"

namespace mozilla::net {

// This authenticator is only used for testing purposes.
class MockHttpAuth : public nsIHttpAuthenticator153,
                     public nsIHttpAuthenticator {
 public:
  NS_DECL_ISUPPORTS
  NS_DECL_NSIHTTPAUTHENTICATOR153
  NS_DECL_NSIHTTPAUTHENTICATOR_52_ADAPTER

  MockHttpAuth() = default;

  static already_AddRefed<nsIHttpAuthenticator153> Create() {
    nsCOMPtr<nsIHttpAuthenticator153> authenticator = new MockHttpAuth();
    return authenticator.forget();
  }

 private:
  virtual ~MockHttpAuth() = default;
};

}  // namespace mozilla::net

#endif  // MockHttpAuth_h_
