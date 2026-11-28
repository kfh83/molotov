/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef nsNSSCertificateDB_h
#define nsNSSCertificateDB_h

#include "ScopedNSSTypes.h"
#include "certt.h"
#include "mozilla/Mutex.h"
#include "mozilla/NotNull.h"
#include "mozilla/RefPtr.h"
#include "nsIX509CertDB.h"
#include "nsString.h"

class nsIArray;

class nsNSSCertificateDB final : public nsIX509CertDB52, public nsIX509CertDB {
 public:
  NS_DECL_THREADSAFE_ISUPPORTS
  NS_DECL_NSIX509CERTDB

  NS_IMETHOD FindCertByNickname(const nsAString& aNickname,
                                nsIX509Cert52** _retval) override;
  NS_IMETHOD FindCertByDBKey(const char* aDBkey,
                             nsIX509Cert52** _retval) override;
  NS_IMETHOD FindEmailEncryptionCert(const nsAString& aNickname,
                                     nsIX509Cert52** _retval) override;
  NS_IMETHOD FindEmailSigningCert(const nsAString& aNickname,
                                  nsIX509Cert52** _retval) override;
  NS_IMETHOD FindCertByEmailAddress(const char* aEmailAddress,
                                    nsIX509Cert52** _retval) override;
  NS_IMETHOD DeleteCertificate(nsIX509Cert52* aCert) override;
  NS_IMETHOD SetCertTrust(nsIX509Cert52* cert, uint32_t type,
                          uint32_t trust) override;
  NS_IMETHOD SetCertTrustFromString(nsIX509Cert52* cert,
                                    const nsACString& trustString) override;
  NS_IMETHOD IsCertTrusted(nsIX509Cert52* cert, uint32_t certType,
                           uint32_t trustType, bool* _retval) override;
  NS_IMETHOD ImportPKCS12File(nsISupports* aToken, nsIFile* aFile) override;
  NS_IMETHOD ExportPKCS12File(nsISupports* aToken, nsIFile* aFile,
                              uint32_t count, nsIX509Cert52** aCerts) override;
  NS_IMETHOD ConstructX509FromBase64(const nsACString& base64,
                                     nsIX509Cert52** _retval) override;
  NS_IMETHOD ConstructX509(const char* certDER, uint32_t length,
                           nsIX509Cert52** _retval) override;
  NS_IMETHOD OpenSignedAppFileAsync(
      AppTrustedRoot trustedRoot, nsIFile* aJarFile,
      nsIOpenSignedAppFileCallback52* callback) override;
  NS_IMETHOD VerifySignedDirectoryAsync(
      AppTrustedRoot trustedRoot, nsIFile* aUnpackedDir,
      nsIVerifySignedDirectoryCallback* callback) override;
  NS_IMETHOD VerifySignedManifestAsync(
      AppTrustedRoot trustedRoot, nsIInputStream* aManifestStream,
      nsIInputStream* aSignatureStream,
      nsIVerifySignedManifestCallback* callback) override;
  NS_IMETHOD AddCert(const nsACString& certDER, const nsACString& aTrust,
                     const nsACString& aName) override;
  NS_IMETHOD VerifyCertAtTime(nsIX509Cert52* aCert, int64_t aUsage,
                              uint32_t aFlags, const char* aHostname,
                              uint64_t aTime, nsIX509CertList** aVerifiedChain,
                              bool* aHasEVPolicy, int32_t* _retval) override;
  NS_IMETHOD VerifyCertNow(nsIX509Cert52* aCert, int64_t aUsage,
                           uint32_t aFlags, const char* aHostname,
                           nsIX509CertList** aVerifiedChain,
                           bool* aHasEVPolicy, int32_t* _retval) override;
  NS_IMETHOD AsyncVerifyCertAtTime(
      nsIX509Cert52* aCert, int64_t aUsage, uint32_t aFlags,
      const char* aHostname, uint64_t aTime,
      nsICertVerificationCallback52* aCallback) override;
  NS_IMETHOD AddCertFromBase64(const nsACString& base64,
                               const nsACString& aTrust,
                               const nsACString& aName) override;
  NS_IMETHOD GetCerts(nsIX509CertList** _retval) override;
  NS_IMETHOD GetEnterpriseRoots(nsIX509CertList** _retval) override;

  // This is a separate static method so nsNSSComponent can use it during NSS
  // initialization. Other code should probably not use it.
  static nsresult FindCertByDBKey(const nsACString& aDBKey,
                                  mozilla::UniqueCERTCertificate& cert);

  static nsresult ConstructCertArrayFromUniqueCertList(
      const mozilla::UniqueCERTCertList& aCertListIn,
      nsTArray<RefPtr<nsIX509Cert>>& aCertListOut);

 protected:
  ~nsNSSCertificateDB() = default;

 private:
  // Use this function to generate a default nickname for a user
  // certificate that is to be imported onto a token.
  static void get_default_nickname(CERTCertificate* cert,
                                   nsIInterfaceRequestor* ctx,
                                   nsCString& nickname);

  static nsresult ImportCACerts(nsTArray<nsTArray<uint8_t>>& CACerts,
                                nsIInterfaceRequestor* ctx);

  static void DisplayCertificateAlert(nsIInterfaceRequestor* ctx,
                                      const char* stringID,
                                      nsIX509Cert* certToShow);

  nsresult getCertsFromPackage(nsTArray<nsTArray<uint8_t>>& collectArgs,
                               uint8_t* data, uint32_t length);
  nsresult handleCACertDownload(mozilla::NotNull<nsIArray*> x509Certs,
                                nsIInterfaceRequestor* ctx);
  nsresult ConstructX509FromSpan(const mozilla::Span<const uint8_t> aInputSpan,
                                 nsIX509Cert** _retval);
};

#define NS_X509CERTDB_CID                     \
  {/* fb0bbc5c-452e-4783-b32c-80124693d871 */ \
   0xfb0bbc5c,                                \
   0x452e,                                    \
   0x4783,                                    \
   {0xb3, 0x2c, 0x80, 0x12, 0x46, 0x93, 0xd8, 0x71}}

SECStatus ChangeCertTrustWithPossibleAuthentication(
    const mozilla::UniqueCERTCertificate& cert, CERTCertTrust& trust,
    void* ctx);

#endif  // nsNSSCertificateDB_h
