/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "nsCrypto.h"

#include "PKCS11ModuleDB.h"
#include "SharedCertVerifier.h"
#include "nsNSSComponent.h"
#include "nsString.h"

using namespace mozilla;
using namespace mozilla::psm;

NS_IMPL_ISUPPORTS(nsPkcs11, nsIPKCS11)

static void ClearTrustCache() {
  RefPtr<SharedCertVerifier> certVerifier(GetDefaultCertVerifier());
  if (certVerifier) {
    certVerifier->ClearTrustCache();
  }
}

NS_IMETHODIMP
nsPkcs11::DeleteModule(const nsAString& aModuleName) {
  if (aModuleName.IsEmpty()) {
    return NS_ERROR_INVALID_ARG;
  }
  nsresult rv =
      PKCS11ModuleDB::DoDeleteModule(NS_ConvertUTF16toUTF8(aModuleName));
  ClearTrustCache();
  return rv;
}

NS_IMETHODIMP
nsPkcs11::AddModule(const nsAString& aModuleName,
                    const nsAString& aLibraryFullPath,
                    int32_t aCryptoMechanismFlags, int32_t aCipherFlags) {
  if (aModuleName.IsEmpty()) {
    return NS_ERROR_INVALID_ARG;
  }
  nsresult rv = PKCS11ModuleDB::DoAddModule(
      NS_ConvertUTF16toUTF8(aModuleName), NS_ConvertUTF16toUTF8(aLibraryFullPath),
      static_cast<uint32_t>(aCryptoMechanismFlags),
      static_cast<uint32_t>(aCipherFlags));
  ClearTrustCache();
  return rv;
}
