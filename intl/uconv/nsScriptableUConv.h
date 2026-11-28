/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef _nsScriptableUConv_h_
#define _nsScriptableUConv_h_

#include "nsIScriptableUConv.h"
#include "nsCOMPtr.h"
#include "nsString.h"
#include "mozilla/Encoding.h"

class nsScriptableUnicodeConverter : public nsIScriptableUnicodeConverter,
                                     public nsIScriptableUnicodeConverter153 {
 public:
  NS_DECL_ISUPPORTS
  NS_DECL_NSISCRIPTABLEUNICODECONVERTER

  NS_IMETHOD GetCharset(nsACString& aCharset) override;
  NS_IMETHOD SetCharset(const nsACString& aCharset) override;

  nsScriptableUnicodeConverter();

 protected:
  virtual ~nsScriptableUnicodeConverter();

  mozilla::UniquePtr<mozilla::Encoder> mEncoder;
  mozilla::UniquePtr<mozilla::Decoder> mDecoder;
  // The label last set through either charset attribute.
  nsCString mCharset;
  bool mIsInternal;

  nsresult InitConverter(const nsACString& aCharset);
};

#endif
