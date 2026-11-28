/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "nsSaveAsCharset.h"
#include "mozilla/Encoding.h"

NS_IMPL_ISUPPORTS(nsSaveAsCharset, nsISaveAsCharset)

NS_IMETHODIMP
nsSaveAsCharset::Init(const nsACString& aCharset, uint32_t aIgnored,
                      uint32_t aAlsoIgnored) {
  const mozilla::Encoding* encoding =
      mozilla::Encoding::ForLabelNoReplacement(aCharset);
  if (!encoding) {
    return NS_ERROR_DOM_ENCODING_NOT_SUPPORTED_ERR;
  }
  mEncoding = encoding;
  encoding->Name(mCharset);
  return NS_OK;
}

// Unmappable characters become decimal NCRs, as in 52.
NS_IMETHODIMP
nsSaveAsCharset::Convert(const nsAString& aIn, nsACString& aOut) {
  if (!mEncoding) {
    return NS_ERROR_DOM_ENCODING_NOT_SUPPORTED_ERR;
  }
  auto [rv, encoding] = mEncoding->Encode(aIn, aOut);
  (void)encoding;
  return NS_FAILED(rv) ? rv : NS_OK;
}

NS_IMETHODIMP
nsSaveAsCharset::GetCharset(nsACString& aCharset) {
  aCharset.Assign(mCharset);
  return NS_OK;
}
