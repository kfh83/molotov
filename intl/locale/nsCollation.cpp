/* -*- Mode: C++; tab-width: 2; indent-tabs-mode: nil; c-basic-offset: 2 -*- */
/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "nsCollation.h"

#include <string.h>

#include "mozilla/RefPtr.h"
#include "nsILocaleService.h"
#include "nsServiceManagerUtils.h"

using mozilla::intl::Collator;
using mozilla::intl::CollatorOptions;
using mozilla::intl::CollatorSensitivity;

NS_IMPL_ISUPPORTS(nsCollationFactory, nsICollationFactory)

NS_IMETHODIMP
nsCollationFactory::CreateCollation(nsILocale* aLocale,
                                    nsICollation** aResult) {
  NS_ENSURE_ARG_POINTER(aResult);
  RefPtr<nsCollation> collation = new nsCollation();
  nsresult rv = collation->Initialize(aLocale);
  NS_ENSURE_SUCCESS(rv, rv);
  collation.forget(aResult);
  return NS_OK;
}

NS_IMPL_ISUPPORTS(nsCollation, nsICollation)

NS_IMETHODIMP
nsCollation::Initialize(nsILocale* aLocale) {
  NS_ENSURE_TRUE(!mInit, NS_ERROR_ALREADY_INITIALIZED);

  nsCOMPtr<nsILocale> locale = aLocale;
  if (!locale) {
    nsCOMPtr<nsILocaleService> localeService =
        do_GetService(NS_LOCALESERVICE_CONTRACTID);
    if (localeService) {
      localeService->GetApplicationLocale(getter_AddRefs(locale));
    }
  }

  nsAutoString localeStr;
  if (locale) {
    locale->GetCategory(u"NSILOCALE_COLLATE"_ns, localeStr);
  }
  localeStr.ReplaceChar('_', '-');
  int32_t dot = localeStr.FindChar('.');
  if (dot >= 0) {
    localeStr.Truncate(dot);
  }
  if (localeStr.IsEmpty()) {
    localeStr.AssignLiteral("en-US");
  }
  CopyUTF16toUTF8(localeStr, mLocale);

  mInit = true;
  return NS_OK;
}

nsresult nsCollation::EnsureCollator(int32_t aStrength) {
  NS_ENSURE_TRUE(mInit, NS_ERROR_NOT_INITIALIZED);
  NS_ENSURE_TRUE(aStrength >= 0 && aStrength < kStrengthCount,
                 NS_ERROR_FAILURE);
  if (mCollators[aStrength]) {
    return NS_OK;
  }

  CollatorOptions options{};
  switch (aStrength) {
    case kCollationCaseInSensitive:
      options.sensitivity = CollatorSensitivity::Base;
      break;
    case kCollationCaseInsensitiveAscii:
      options.sensitivity = CollatorSensitivity::Accent;
      break;
    case kCollationAccentInsenstive:
      options.sensitivity = CollatorSensitivity::Case;
      break;
    default:
      options.sensitivity = CollatorSensitivity::Variant;
      break;
  }

  auto result = Collator::TryCreate(mLocale, options);
  if (result.isOk()) {
    mCollators[aStrength] = result.unwrap();
    return NS_OK;
  }
  auto fallback =
      Collator::TryCreate(mozilla::MakeStringSpan("en-US"), options);
  NS_ENSURE_TRUE(fallback.isOk(), NS_ERROR_FAILURE);
  mCollators[aStrength] = fallback.unwrap();
  return NS_OK;
}

nsresult nsCollation::CompareStrings(int32_t aStrength,
                                     const nsAString& aString1,
                                     const nsAString& aString2,
                                     int32_t* aResult) {
  NS_ENSURE_ARG_POINTER(aResult);
  nsresult rv = EnsureCollator(aStrength);
  NS_ENSURE_SUCCESS(rv, rv);

  int32_t result = mCollators[aStrength]->CompareUTF16(aString1, aString2);
  *aResult = result < 0 ? -1 : (result > 0 ? 1 : 0);
  return NS_OK;
}

// A key is the strength followed by the UTF-16 code units of the string;
// CompareRawSortKey collates the strings back out of the keys.
NS_IMETHODIMP
nsCollation::AllocateRawSortKey(int32_t aStrength, const nsAString& aStringIn,
                                uint8_t** aKey, uint32_t* aOutLen) {
  NS_ENSURE_ARG_POINTER(aKey);
  NS_ENSURE_ARG_POINTER(aOutLen);
  nsresult rv = EnsureCollator(aStrength);
  NS_ENSURE_SUCCESS(rv, rv);

  uint32_t byteLen = 1 + aStringIn.Length() * sizeof(char16_t);
  uint8_t* key = static_cast<uint8_t*>(moz_xmalloc(byteLen));
  key[0] = uint8_t(aStrength);
  memcpy(key + 1, aStringIn.BeginReading(),
         aStringIn.Length() * sizeof(char16_t));
  *aKey = key;
  *aOutLen = byteLen;
  return NS_OK;
}

static void KeyToString(const uint8_t* aKey, uint32_t aLen,
                        nsAString& aString) {
  uint32_t units = aLen > 1 ? (aLen - 1) / sizeof(char16_t) : 0;
  aString.SetLength(units);
  if (units) {
    memcpy(aString.BeginWriting(), aKey + 1, units * sizeof(char16_t));
  }
}

NS_IMETHODIMP
nsCollation::CompareRawSortKey(const uint8_t* aKey1, uint32_t aLen1,
                               const uint8_t* aKey2, uint32_t aLen2,
                               int32_t* aResult) {
  NS_ENSURE_ARG_POINTER(aResult);
  NS_ENSURE_TRUE(aKey1 && aKey2 && aLen1 && aLen2, NS_ERROR_INVALID_ARG);

  nsAutoString string1;
  nsAutoString string2;
  KeyToString(aKey1, aLen1, string1);
  KeyToString(aKey2, aLen2, string2);
  return CompareStrings(aKey1[0], string1, string2, aResult);
}
