/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "nsEntityConverter.h"
#include "nsString.h"
#include "nsServiceManagerUtils.h"

NS_IMPL_ISUPPORTS(nsEntityConverter, nsIEntityConverter)

nsIStringBundle* nsEntityConverter::GetVersionBundleInstance(
    uint32_t aVersion) {
  switch (aVersion) {
    case nsIEntityConverter::html40Latin1:
      if (!mHTML40Latin1Bundle) {
        mHTML40Latin1Bundle = LoadEntityBundle("html40Latin1.properties");
      }
      return mHTML40Latin1Bundle;
    case nsIEntityConverter::html40Symbols:
      if (!mHTML40SymbolsBundle) {
        mHTML40SymbolsBundle = LoadEntityBundle("html40Symbols.properties");
      }
      return mHTML40SymbolsBundle;
    case nsIEntityConverter::html40Special:
      if (!mHTML40SpecialBundle) {
        mHTML40SpecialBundle = LoadEntityBundle("html40Special.properties");
      }
      return mHTML40SpecialBundle;
    case nsIEntityConverter::mathml20:
      if (!mMathML20Bundle) {
        mMathML20Bundle = LoadEntityBundle("mathml20.properties");
      }
      return mMathML20Bundle;
    default:
      return nullptr;
  }
}

already_AddRefed<nsIStringBundle> nsEntityConverter::LoadEntityBundle(
    const char* aFileName) {
  nsAutoCString url("resource://gre/res/entityTables/");
  url.Append(aFileName);

  nsCOMPtr<nsIStringBundleService> bundleService =
      do_GetService(NS_STRINGBUNDLE_CONTRACTID);
  NS_ENSURE_TRUE(bundleService, nullptr);

  nsCOMPtr<nsIStringBundle> bundle;
  nsresult rv = bundleService->CreateBundle(url.get(), getter_AddRefs(bundle));
  NS_ENSURE_SUCCESS(rv, nullptr);
  return bundle.forget();
}

bool nsEntityConverter::Lookup(uint32_t aCharacter, uint32_t aEntityVersion,
                               nsAString& aEntity) {
  nsAutoCString key("entity.");
  key.AppendInt(aCharacter);

  for (uint32_t mask = 1, mask2 = 0xFFFFFFFFL; (0 != (aEntityVersion & mask2));
       mask <<= 1, mask2 <<= 1) {
    if (0 == (aEntityVersion & mask)) {
      continue;
    }
    nsIStringBundle* entities = GetVersionBundleInstance(aEntityVersion & mask);
    if (!entities) {
      continue;
    }
    if (NS_SUCCEEDED(entities->GetStringFromName(key.get(), aEntity))) {
      return true;
    }
  }
  return false;
}

NS_IMETHODIMP
nsEntityConverter::ConvertToEntity(char16_t aCharacter,
                                   uint32_t aEntityVersion, char** _retval) {
  return ConvertUTF32ToEntity(uint32_t(aCharacter), aEntityVersion, _retval);
}

NS_IMETHODIMP
nsEntityConverter::ConvertUTF32ToEntity(uint32_t aCharacter,
                                        uint32_t aEntityVersion,
                                        char** _retval) {
  NS_ENSURE_ARG_POINTER(_retval);
  *_retval = nullptr;

  nsAutoString value;
  if (Lookup(aCharacter, aEntityVersion, value)) {
    *_retval = ToNewCString(NS_LossyConvertUTF16toASCII(value));
    return NS_OK;
  }
  return NS_ERROR_ILLEGAL_VALUE;
}

NS_IMETHODIMP
nsEntityConverter::ConvertToEntities(const char16_t* aInString,
                                     uint32_t aEntityVersion,
                                     char16_t** _retval) {
  NS_ENSURE_ARG_POINTER(aInString);
  NS_ENSURE_ARG_POINTER(_retval);
  *_retval = nullptr;

  nsString outString;
  uint32_t len = NS_strlen(aInString);
  for (uint32_t i = 0; i < len; i++) {
    uint32_t character = aInString[i];
    uint32_t units = 1;
    if (NS_IS_HIGH_SURROGATE(aInString[i]) && i + 2 < len &&
        NS_IS_LOW_SURROGATE(aInString[i + 1])) {
      character = SURROGATE_TO_UCS4(aInString[i], aInString[i + 1]);
      units = 2;
    }

    nsAutoString entity;
    if (Lookup(character, aEntityVersion, entity)) {
      outString.Append(entity);
    } else {
      outString.Append(&aInString[i], units);
    }
    i += units - 1;
  }

  *_retval = ToNewUnicode(outString);
  return NS_OK;
}
