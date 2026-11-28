/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef nsStringBundleTextOverride_h__
#define nsStringBundleTextOverride_h__

#include "nsIStringBundleOverride.h"
#include "nsCOMPtr.h"

class nsIPersistentProperties153;

#define NS_STRINGBUNDLETEXTOVERRIDE_CONTRACTID \
  "@mozilla.org/intl/stringbundle/text-override;1"

// Overrides string bundle entries from <app chrome dir>/custom-strings.txt.
class nsStringBundleTextOverride final : public nsIStringBundleOverride {
 public:
  nsStringBundleTextOverride() = default;

  nsresult Init();

  NS_DECL_ISUPPORTS
  NS_DECL_NSISTRINGBUNDLEOVERRIDE

 private:
  nsCOMPtr<nsIPersistentProperties153> mValues;

  ~nsStringBundleTextOverride() = default;
};

#endif
