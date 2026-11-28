/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef nsSSLStatus_h
#define nsSSLStatus_h

#include "mozilla/Maybe.h"
#include "nsCOMPtr.h"
#include "nsISSLStatus.h"
#include "nsISerializable.h"
#include "nsITransportSecurityInfo.h"
#include "nsIX509Cert.h"

// The connection details of a TransportSecurityInfo in the shape of
// nsISSLStatus.
class nsSSLStatus final : public nsISSLStatus, public nsISerializable {
 public:
  NS_DECL_THREADSAFE_ISUPPORTS
  NS_DECL_NSISSLSTATUS
  NS_DECL_NSISERIALIZABLE

  // For deserialization.
  nsSSLStatus();
  nsSSLStatus(nsIX509Cert* aServerCert, mozilla::Maybe<uint16_t> aCipherSuite,
              mozilla::Maybe<uint16_t> aProtocolVersion,
              uint16_t aCertificateTransparencyStatus,
              mozilla::Maybe<nsITransportSecurityInfo::OverridableErrorCategory>
                  aOverridableErrorCategory,
              mozilla::Maybe<bool> aIsEV);

 private:
  ~nsSSLStatus() = default;

  nsCOMPtr<nsIX509Cert52> mServerCert;
  uint16_t mCipherSuite;
  uint16_t mProtocolVersion;
  uint16_t mCertificateTransparencyStatus;

  bool mIsDomainMismatch;
  bool mIsNotValidAtThisTime;
  bool mIsUntrusted;
  bool mIsEV;

  bool mHasIsEVStatus;
  bool mHaveCipherSuiteAndProtocol;
  bool mHaveCertErrorBits;
};

#define NS_SSLSTATUS_CID \
  {0xe2f14826, 0x9e70, 0x4647, {0xb2, 0x3f, 0x10, 0x10, 0xf5, 0x12, 0x46, 0x28}}

#endif  // nsSSLStatus_h
