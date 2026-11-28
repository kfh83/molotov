/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef mozilla_CSSOM52_h
#define mozilla_CSSOM52_h

#include "mozilla/AlreadyAddRefed.h"
#include "mozilla/RefPtr.h"
#include "nsID.h"

class nsICSSDeclaration;
class nsISupports;

namespace mozilla {
class StyleSheet;
namespace css {
class Rule;
}  // namespace css
namespace dom {
class CSSRuleList;
class MediaList;
}  // namespace dom

// Firefox 52's nsIDOMStyleSheet/nsIDOMCSS*/nsIDOMMediaList, implemented by
// tear-offs that forward every other IID to the wrapped object. Each returns
// a new tear-off as aIID, or null when the 52 counterpart of the object did
// not implement aIID.
already_AddRefed<nsISupports> CSSOM52Tearoff(StyleSheet* aSheet,
                                             const nsIID& aIID);
already_AddRefed<nsISupports> CSSOM52Tearoff(css::Rule* aRule,
                                             const nsIID& aIID);
already_AddRefed<nsISupports> CSSOM52Tearoff(nsICSSDeclaration* aDecl,
                                             const nsIID& aIID);
already_AddRefed<nsISupports> CSSOM52Tearoff(dom::CSSRuleList* aList,
                                             const nsIID& aIID);
already_AddRefed<nsISupports> CSSOM52Tearoff(dom::MediaList* aList,
                                             const nsIID& aIID);

}  // namespace mozilla

#define NS_INTERFACE_MAP_ENTRY_CSSOM52                              \
  if (RefPtr<nsISupports> tearoff52 =                               \
          mozilla::CSSOM52Tearoff(this, aIID)) {                    \
    *aInstancePtr = tearoff52.forget().take();                      \
    return NS_OK;                                                   \
  } else

#endif  // mozilla_CSSOM52_h
