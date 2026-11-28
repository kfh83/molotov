/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef nsHttpNTLMAuth_h_
#define nsHttpNTLMAuth_h_

#include "mozilla/net/HttpAuthenticator52.h"
#include "mozilla/StaticPtr.h"

namespace mozilla {
namespace net {

class nsHttpNTLMAuth : public nsIHttpAuthenticator153,
                       public nsIHttpAuthenticator {
 public:
  NS_DECL_ISUPPORTS
  NS_DECL_NSIHTTPAUTHENTICATOR153
  NS_DECL_NSIHTTPAUTHENTICATOR_52_ADAPTER

  nsHttpNTLMAuth() = default;

  static already_AddRefed<nsIHttpAuthenticator153> GetOrCreate();

 private:
  virtual ~nsHttpNTLMAuth() = default;

  static StaticRefPtr<nsHttpNTLMAuth> gSingleton;
};

}  // namespace net
}  // namespace mozilla

#endif  // !nsHttpNTLMAuth_h_
