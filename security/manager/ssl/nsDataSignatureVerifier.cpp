/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "nsDataSignatureVerifier.h"

#include "CertVerifier.h"
#include "NSSErrorsService.h"
#include "ScopedNSSTypes.h"
#include "SharedCertVerifier.h"
#include "cms.h"
#include "cryptohi.h"
#include "keyhi.h"
#include "mozilla/Casting.h"
#include "mozpkix/pkixnss.h"
#include "mozpkix/pkixtypes.h"
#include "nsCOMPtr.h"
#include "nsNSSCertificate.h"
#include "nsNSSComponent.h"
#include "nssb64.h"
#include "secerr.h"

using namespace mozilla;
using namespace mozilla::pkix;
using namespace mozilla::psm;

SEC_ASN1_MKSUB(SECOID_AlgorithmIDTemplate)

NS_IMPL_ISUPPORTS(nsDataSignatureVerifier, nsIDataSignatureVerifier)

static const SEC_ASN1Template CERT_SignatureDataTemplate[] = {
    {SEC_ASN1_SEQUENCE, 0, nullptr, sizeof(CERTSignedData)},
    {
        SEC_ASN1_INLINE | SEC_ASN1_XTRN,
        offsetof(CERTSignedData, signatureAlgorithm),
        SEC_ASN1_SUB(SECOID_AlgorithmIDTemplate),
    },
    {
        SEC_ASN1_BIT_STRING,
        offsetof(CERTSignedData, signature),
    },
    {
        0,
    }};

NS_IMETHODIMP
nsDataSignatureVerifier::VerifyData(const nsACString& aData,
                                    const nsACString& aSignature,
                                    const nsACString& aPublicKey,
                                    bool* _retval) {
  NS_ENSURE_ARG_POINTER(_retval);

  UniquePLArenaPool arena(PORT_NewArena(DER_DEFAULT_CHUNKSIZE));
  if (!arena) {
    return NS_ERROR_OUT_OF_MEMORY;
  }

  SECItem keyItem;
  PORT_Memset(&keyItem, 0, sizeof(SECItem));
  if (!NSSBase64_DecodeBuffer(arena.get(), &keyItem,
                              PromiseFlatCString(aPublicKey).get(),
                              aPublicKey.Length())) {
    return NS_ERROR_FAILURE;
  }

  UniqueCERTSubjectPublicKeyInfo pki(
      SECKEY_DecodeDERSubjectPublicKeyInfo(&keyItem));
  if (!pki) {
    return NS_ERROR_FAILURE;
  }

  UniqueSECKEYPublicKey publicKey(SECKEY_ExtractPublicKey(pki.get()));
  if (!publicKey) {
    return NS_ERROR_FAILURE;
  }

  SECItem signatureItem;
  PORT_Memset(&signatureItem, 0, sizeof(SECItem));
  if (!NSSBase64_DecodeBuffer(arena.get(), &signatureItem,
                              PromiseFlatCString(aSignature).get(),
                              aSignature.Length())) {
    return NS_ERROR_FAILURE;
  }

  CERTSignedData sigData;
  PORT_Memset(&sigData, 0, sizeof(CERTSignedData));
  SECStatus srv = SEC_QuickDERDecodeItem(
      arena.get(), &sigData, CERT_SignatureDataTemplate, &signatureItem);
  if (srv != SECSuccess) {
    return NS_ERROR_FAILURE;
  }

  DER_ConvertBitString(&(sigData.signature));
  srv = VFY_VerifyDataWithAlgorithmID(
      BitwiseCast<const unsigned char*, const char*>(
          PromiseFlatCString(aData).get()),
      aData.Length(), publicKey.get(), &(sigData.signature),
      &(sigData.signatureAlgorithm), nullptr, nullptr);

  *_retval = (srv == SECSuccess);

  return NS_OK;
}

static nsresult VerifySignerCertificate(
    CERTCertificate* aCert, nsTArray<nsTArray<uint8_t>>&& aExtraCerts,
    nsCOMPtr<nsIX509Cert52>& aSigningCert) {
  aSigningCert = new nsNSSCertificate(aCert);

  RefPtr<SharedCertVerifier> certVerifier(GetDefaultCertVerifier());
  NS_ENSURE_TRUE(certVerifier, NS_ERROR_UNEXPECTED);

  nsTArray<uint8_t> certBytes;
  certBytes.AppendElements(aCert->derCert.data, aCert->derCert.len);
  nsTArray<nsTArray<uint8_t>> builtChain;
  mozilla::pkix::Result result = certVerifier->VerifyCert(
      certBytes, VerifyUsage::ObjectSigner, Now(), nullptr, nullptr,
      builtChain, 0, Some(std::move(aExtraCerts)));
  if (result != Success) {
    return GetXPCOMFromNSSError(MapResultToPRErrorCode(result));
  }
  return NS_OK;
}

static nsresult VerifyCMSDetachedSignatureIncludingCertificate(
    const SECItem& buffer, const SECItem& detachedDigest,
    nsCOMPtr<nsIX509Cert52>& aSigningCert) {
  if (NS_WARN_IF(!buffer.data && buffer.len > 0) ||
      NS_WARN_IF(!detachedDigest.data && detachedDigest.len > 0)) {
    return NS_ERROR_INVALID_ARG;
  }

  UniqueNSSCMSMessage cmsMsg(NSS_CMSMessage_CreateFromDER(
      const_cast<SECItem*>(&buffer), nullptr, nullptr, nullptr, nullptr,
      nullptr, nullptr));
  if (!cmsMsg) {
    return NS_ERROR_CMS_VERIFY_ERROR_PROCESSING;
  }

  if (!NSS_CMSMessage_IsSigned(cmsMsg.get())) {
    return NS_ERROR_CMS_VERIFY_NOT_SIGNED;
  }

  NSSCMSContentInfo* cinfo = NSS_CMSMessage_ContentLevel(cmsMsg.get(), 0);
  if (!cinfo) {
    return NS_ERROR_CMS_VERIFY_NO_CONTENT_INFO;
  }

  if (NSS_CMSContentInfo_GetContentTypeTag(cinfo) !=
      SEC_OID_PKCS7_SIGNED_DATA) {
    return NS_ERROR_CMS_VERIFY_NO_CONTENT_INFO;
  }

  NSSCMSSignedData* signedData =
      static_cast<NSSCMSSignedData*>(NSS_CMSContentInfo_GetContent(cinfo));
  if (!signedData) {
    return NS_ERROR_CMS_VERIFY_NO_CONTENT_INFO;
  }

  if (NSS_CMSSignedData_SetDigestValue(signedData, SEC_OID_SHA1,
                                       const_cast<SECItem*>(&detachedDigest))) {
    return NS_ERROR_CMS_VERIFY_BAD_DIGEST;
  }

  nsTArray<nsTArray<uint8_t>> extraCerts;
  if (signedData->rawCerts) {
    for (size_t i = 0; signedData->rawCerts[i]; ++i) {
      extraCerts.AppendElement()->AppendElements(signedData->rawCerts[i]->data,
                                                 signedData->rawCerts[i]->len);
    }
  }

  int numSigners = NSS_CMSSignedData_SignerInfoCount(signedData);
  if (NS_WARN_IF(numSigners != 1)) {
    return NS_ERROR_CMS_VERIFY_ERROR_PROCESSING;
  }
  NSSCMSSignerInfo* signer = NSS_CMSSignedData_GetSignerInfo(signedData, 0);
  if (NS_WARN_IF(!signer)) {
    return NS_ERROR_CMS_VERIFY_ERROR_PROCESSING;
  }
  CERTCertificate* signerCert =
      NSS_CMSSignerInfo_GetSigningCertificate(signer, CERT_GetDefaultCertDB());
  if (!signerCert) {
    return NS_ERROR_CMS_VERIFY_ERROR_PROCESSING;
  }

  nsresult rv = VerifySignerCertificate(signerCert, std::move(extraCerts),
                                        aSigningCert);
  if (NS_WARN_IF(NS_FAILED(rv))) {
    return rv;
  }

  SECOidData* contentTypeOidData =
      SECOID_FindOID(&signedData->contentInfo.contentType);
  if (!contentTypeOidData) {
    return NS_ERROR_CMS_VERIFY_ERROR_PROCESSING;
  }

  return MapSECStatus(NSS_CMSSignerInfo_Verify(
      signer, const_cast<SECItem*>(&detachedDigest),
      &contentTypeOidData->oid));
}

NS_IMETHODIMP
nsDataSignatureVerifier::VerifySignature(const char* aRSABuf,
                                         uint32_t aRSABufLen,
                                         const char* aPlaintext,
                                         uint32_t aPlaintextLen,
                                         int32_t* aErrorCode,
                                         nsIX509Cert52** aSigningCert) {
  if (!aRSABuf || !aPlaintext || !aErrorCode || !aSigningCert) {
    return NS_ERROR_INVALID_ARG;
  }

  *aErrorCode = VERIFY_ERROR_OTHER;
  *aSigningCert = nullptr;

  nsTArray<uint8_t> digest;
  nsresult rv = Digest::DigestBuf(
      SEC_OID_SHA1, BitwiseCast<const uint8_t*, const char*>(aPlaintext),
      aPlaintextLen, digest);
  if (NS_WARN_IF(NS_FAILED(rv))) {
    return rv;
  }
  SECItem digestItem = {siBuffer, digest.Elements(),
                        static_cast<unsigned int>(digest.Length())};

  SECItem buffer = {siBuffer, BitwiseCast<unsigned char*, const char*>(aRSABuf),
                    aRSABufLen};

  nsCOMPtr<nsIX509Cert52> signingCert;
  rv = VerifyCMSDetachedSignatureIncludingCertificate(buffer, digestItem,
                                                      signingCert);
  if (NS_SUCCEEDED(rv)) {
    *aErrorCode = VERIFY_OK;
  } else if (NS_ERROR_GET_MODULE(rv) == NS_ERROR_MODULE_SECURITY) {
    if (rv == GetXPCOMFromNSSError(SEC_ERROR_UNKNOWN_ISSUER)) {
      *aErrorCode = VERIFY_ERROR_UNKNOWN_ISSUER;
    } else {
      *aErrorCode = VERIFY_ERROR_OTHER;
    }
    rv = NS_OK;
  }
  if (rv == NS_OK) {
    signingCert.forget(aSigningCert);
  }

  return rv;
}
