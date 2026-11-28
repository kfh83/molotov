/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef nsHTMLFormatConverter_h_
#define nsHTMLFormatConverter_h_

#include "nsCOMPtr.h"
#include "nsIFormatConverter.h"
#include "nsString.h"

class nsIMutableArray;

class nsHTMLFormatConverter : public nsIFormatConverter153,
                              public nsIFormatConverter {
 public:
  nsHTMLFormatConverter();

  // nsISupports
  NS_DECL_ISUPPORTS
  NS_DECL_NSIFORMATCONVERTER153

  // nsIFormatConverter (52); CanConvert is shared.
  NS_IMETHOD GetInputDataFlavors(nsIArray** aRetval) override;
  NS_IMETHOD GetOutputDataFlavors(nsIArray** aRetval) override;
  NS_IMETHOD Convert(const char* aFromDataFlavor, nsISupports* aFromData,
                     uint32_t aDataLen, const char* aToDataFlavor,
                     nsISupports** aToData, uint32_t* aDataToLen) override;

 protected:
  virtual ~nsHTMLFormatConverter();

  NS_IMETHOD ConvertFromHTMLToUnicode(const nsAutoString& aFromStr,
                                      nsAutoString& aToStr);
  NS_IMETHOD ConvertFromHTMLToAOLMail(const nsAutoString& aFromStr,
                                      nsAutoString& aToStr);
};

#endif  // nsHTMLFormatConverter_h_
