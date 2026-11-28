/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef nsCryptoHash_h
#define nsCryptoHash_h

#include "ScopedNSSTypes.h"
#include "nsICryptoHMAC.h"

#define NS_CRYPTO_HMAC_CID \
  {0xa496d0a2, 0xdff7, 0x4e23, {0xbd, 0x65, 0x1c, 0xa7, 0x42, 0xfa, 0x17, 0x8a}}

class nsCryptoHMAC final : public nsICryptoHMAC {
 public:
  NS_DECL_THREADSAFE_ISUPPORTS
  NS_DECL_NSICRYPTOHMAC

  nsCryptoHMAC() = default;

 private:
  ~nsCryptoHMAC() = default;

  mozilla::UniquePK11Context mHMACContext;
};

#endif  // nsCryptoHash_h
