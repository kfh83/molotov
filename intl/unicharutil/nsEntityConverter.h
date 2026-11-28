/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef nsEntityConverter_h__
#define nsEntityConverter_h__

#include "nsIEntityConverter.h"
#include "nsIStringBundle.h"
#include "nsCOMPtr.h"

class nsEntityConverter final : public nsIEntityConverter {
 public:
  NS_DECL_ISUPPORTS
  NS_DECL_NSIENTITYCONVERTER

  nsEntityConverter() = default;

 private:
  ~nsEntityConverter() = default;

  nsIStringBundle* GetVersionBundleInstance(uint32_t aVersion);
  static already_AddRefed<nsIStringBundle> LoadEntityBundle(
      const char* aFileName);
  bool Lookup(uint32_t aCharacter, uint32_t aEntityVersion,
              nsAString& aEntity);

  nsCOMPtr<nsIStringBundle> mHTML40Latin1Bundle;
  nsCOMPtr<nsIStringBundle> mHTML40SymbolsBundle;
  nsCOMPtr<nsIStringBundle> mHTML40SpecialBundle;
  nsCOMPtr<nsIStringBundle> mMathML20Bundle;
};

#endif
