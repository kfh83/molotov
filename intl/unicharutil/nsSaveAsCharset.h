/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef nsSaveAsCharset_h_
#define nsSaveAsCharset_h_

#include "nsISaveAsCharset.h"
#include "nsString.h"

namespace mozilla {
class Encoding;
}

class nsSaveAsCharset final : public nsISaveAsCharset {
 public:
  NS_DECL_ISUPPORTS
  NS_DECL_NSISAVEASCHARSET

  nsSaveAsCharset() = default;

 private:
  ~nsSaveAsCharset() = default;

  const mozilla::Encoding* mEncoding = nullptr;
  nsCString mCharset;
};

#endif
