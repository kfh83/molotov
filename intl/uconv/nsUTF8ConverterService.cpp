/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "nsUTF8ConverterService.h"
#include "mozilla/Encoding.h"
#include "nsEscape.h"
#include "nsString.h"
#include "mozilla/TextUtils.h"
#include "mozilla/Utf8.h"

using mozilla::IsAscii;
using mozilla::IsUtf8;

NS_IMPL_ISUPPORTS(nsUTF8ConverterService, nsIUTF8ConverterService)

static nsresult ToUTF8(const nsACString& aString, const char* aCharset,
                       bool aAllowSubstitution, nsACString& aResult) {
  if (!aCharset || !*aCharset) {
    return NS_ERROR_INVALID_ARG;
  }

  const mozilla::Encoding* encoding =
      mozilla::Encoding::ForLabelNoReplacement(nsDependentCString(aCharset));
  if (!encoding) {
    return NS_ERROR_UCONV_NOCONV;
  }
  if (aAllowSubstitution) {
    return encoding->DecodeWithoutBOMHandling(aString, aResult);
  }
  return encoding->DecodeWithoutBOMHandlingAndWithoutReplacement(aString,
                                                                 aResult);
}

NS_IMETHODIMP
nsUTF8ConverterService::ConvertStringToUTF8(const nsACString& aString,
                                            const char* aCharset,
                                            bool aSkipCheck,
                                            bool aAllowSubstitution,
                                            uint8_t aOptionalArgc,
                                            nsACString& aUTF8String) {
  bool allowSubstitution = (aOptionalArgc == 1) ? aAllowSubstitution : true;

  if (!aSkipCheck && (IsAscii(aString) || IsUtf8(aString))) {
    aUTF8String = aString;
    return NS_OK;
  }

  aUTF8String.Truncate();

  nsresult rv = ToUTF8(aString, aCharset, allowSubstitution, aUTF8String);

  // The caller's hunch may be wrong and the input may actually be UTF-8.
  if (aSkipCheck && NS_FAILED(rv) && IsUtf8(aString)) {
    aUTF8String = aString;
    return NS_OK;
  }

  return rv;
}

NS_IMETHODIMP
nsUTF8ConverterService::ConvertURISpecToUTF8(const nsACString& aSpec,
                                             const char* aCharset,
                                             nsACString& aUTF8Spec) {
  // assume UTF-8 if the spec contains unescaped non-ASCII characters.
  if (!IsAscii(aSpec)) {
    aUTF8Spec = aSpec;
    return NS_OK;
  }

  aUTF8Spec.Truncate();

  nsAutoCString unescapedSpec;
  bool written = NS_UnescapeURL(PromiseFlatCString(aSpec).get(),
                                aSpec.Length(), esc_OnlyNonASCII,
                                unescapedSpec);

  if (!written) {
    aUTF8Spec = aSpec;
    return NS_OK;
  }
  if (IsAscii(unescapedSpec) || IsUtf8(unescapedSpec)) {
    aUTF8Spec = unescapedSpec;
    return NS_OK;
  }

  return ToUTF8(unescapedSpec, aCharset, true, aUTF8Spec);
}
