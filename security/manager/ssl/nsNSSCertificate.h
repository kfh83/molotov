/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef nsNSSCertificate_h
#define nsNSSCertificate_h

#include "ScopedNSSTypes.h"
#include "certt.h"
#include "mozilla/DataMutex.h"
#include "mozilla/Maybe.h"
#include "nsCOMPtr.h"
#include "nsIClassInfoImpl.h"
#include "nsISerializable.h"
#include "nsIX509Cert.h"
#include "nsIX509CertList.h"
#include "nsStringFwd.h"
#include "nsTArray.h"

class nsNSSCertificate final : public nsIX509Cert52,
                               public nsIX509Cert,
                               public nsISerializable,
                               public nsIClassInfo,
                               public nsIClassInfo153 {
 public:
  NS_DECL_THREADSAFE_ISUPPORTS
  NS_DECL_NSIX509CERT
  NS_DECL_NSISERIALIZABLE
  NS_DECL_NSICLASSINFO153
  NS_DECL_NSICLASSINFO_52_ADAPTERS

  NS_IMETHOD GetNickname(nsAString& aNickname) override;
  NS_IMETHOD GetIsBuiltInRoot(bool* aIsBuiltInRoot) override;
  NS_IMETHOD GetEmailAddresses(uint32_t* aLength,
                               char16_t*** aAddresses) override;
  NS_IMETHOD GetIssuer(nsIX509Cert52** aIssuer) override;
  NS_IMETHOD GetValidity(nsIX509CertValidity52** aValidity) override;
  NS_IMETHOD GetWindowTitle(nsAString& aWindowTitle) override;
  NS_IMETHOD GetIsSelfSigned(bool* aIsSelfSigned) override;
  NS_IMETHOD GetChain(nsIArray** aChain) override;
  NS_IMETHOD GetKeyUsages(nsAString& aKeyUsages) override;
  NS_IMETHOD GetASN1Structure(nsIASN1Object** aASN1Structure) override;
  NS_IMETHOD GetRawDER(uint32_t* aLength, uint8_t** aData) override;
  NS_IMETHOD Equals(nsIX509Cert52* aOther, bool* aResult) override;
  NS_IMETHOD ExportAsCMS(uint32_t aChainMode, uint32_t* aLength,
                         uint8_t** aData) override;
  NS_IMETHOD GetAllTokenNames(uint32_t* aLength,
                              char16_t*** aTokenNames) override;
  NS_IMETHOD MarkForPermDeletion() override;

  nsNSSCertificate();
  explicit nsNSSCertificate(CERTCertificate* cert);
  explicit nsNSSCertificate(nsTArray<uint8_t>&& der);

 private:
  ~nsNSSCertificate() = default;
  nsresult GetCertificateHash(nsAString& aFingerprint, SECOidTag aHashAlg);
  mozilla::UniqueCERTCertificate GetOrInstantiateCert();

  nsTArray<uint8_t> mDER;
  // There may be multiple threads running when mCert is actually instantiated,
  // so it must be protected by a mutex.
  mozilla::DataMutex<mozilla::Maybe<mozilla::UniqueCERTCertificate>> mCert;
};

class nsNSSCertList final : public nsIX509CertList {
 public:
  NS_DECL_THREADSAFE_ISUPPORTS
  NS_DECL_NSIX509CERTLIST

  nsNSSCertList() = default;
  explicit nsNSSCertList(nsTArray<RefPtr<nsIX509Cert>>&& aCerts);

  const nsTArray<RefPtr<nsIX509Cert>>& Certs() const { return mCerts; }

 private:
  ~nsNSSCertList() = default;

  nsTArray<RefPtr<nsIX509Cert>> mCerts;
  mozilla::UniqueCERTCertList mRawCertList;
};

#define NS_X509CERT_CID                       \
  {/* 660a3226-915c-4ffb-bb20-8985a632df05 */ \
   0x660a3226,                                \
   0x915c,                                    \
   0x4ffb,                                    \
   {0xbb, 0x20, 0x89, 0x85, 0xa6, 0x32, 0xdf, 0x05}}

#endif  // nsNSSCertificate_h
