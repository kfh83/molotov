/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef NSTHEBESFONTENUMERATOR_H_
#define NSTHEBESFONTENUMERATOR_H_

#include "nsIFontEnumerator.h"  // for NS_DECL_NSIFONTENUMERATOR, etc
#include "nsISupports.h"        // for NS_DECL_ISUPPORTS

class nsThebesFontEnumerator final : public nsIFontEnumerator,
                                     public nsIFontEnumerator153 {
  ~nsThebesFontEnumerator() = default;

 public:
  nsThebesFontEnumerator();

  NS_DECL_ISUPPORTS

  NS_DECL_NSIFONTENUMERATOR153
  NS_IMETHOD EnumerateAllFonts(uint32_t* aCount, char16_t*** aResult) override;
  NS_IMETHOD EnumerateFonts(const char* aLangGroup, const char* aGeneric,
                            uint32_t* aCount, char16_t*** aResult) override;
  NS_IMETHOD UpdateFontList(bool* aResult) override;
};

#endif /* NSTHEBESFONTENUMERATOR_H_ */
