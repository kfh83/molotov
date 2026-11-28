/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef nsParserUtils_h
#define nsParserUtils_h

#include "nsIParserUtils.h"
#include "nsIScriptableUnescapeHTML.h"

class nsParserUtils final : public nsIScriptableUnescapeHTML,
                            public nsIParserUtils,
                            public nsIParserUtils153 {
  ~nsParserUtils() = default;

 public:
  NS_DECL_ISUPPORTS
  NS_DECL_NSISCRIPTABLEUNESCAPEHTML
  NS_DECL_NSIPARSERUTILS153

  NS_IMETHOD ParseFragment(const nsAString& aFragment, uint32_t aFlags,
                           bool aIsXML, nsIURI* aBaseURI,
                           nsIDOMElement* aElement,
                           nsIDOMDocumentFragment** aReturn) override;
};

#endif  // nsParserUtils_h
