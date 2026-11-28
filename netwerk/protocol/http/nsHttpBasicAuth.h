/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef nsBasicAuth_h_
#define nsBasicAuth_h_

#include "mozilla/net/HttpAuthenticator52.h"
#include "mozilla/StaticPtr.h"

namespace mozilla {
namespace net {

//-----------------------------------------------------------------------------
// The nsHttpBasicAuth class produces HTTP Basic-auth responses for a username/
// (optional)password pair, BASE64("user:pass").
//-----------------------------------------------------------------------------

class nsHttpBasicAuth : public nsIHttpAuthenticator153,
                        public nsIHttpAuthenticator {
 public:
  NS_DECL_ISUPPORTS
  NS_DECL_NSIHTTPAUTHENTICATOR153
  NS_DECL_NSIHTTPAUTHENTICATOR_52_ADAPTER

  nsHttpBasicAuth() = default;

  static already_AddRefed<nsIHttpAuthenticator153> GetOrCreate();

 private:
  virtual ~nsHttpBasicAuth() = default;

  static StaticRefPtr<nsHttpBasicAuth> gSingleton;
};

}  // namespace net
}  // namespace mozilla

#endif  // !nsHttpBasicAuth_h__
