/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef nsProperties_h_
#define nsProperties_h_

#include "nsIProperties.h"
#include "nsInterfaceHashtable.h"
#include "nsHashKeys.h"

typedef nsInterfaceHashtable<nsCharPtrHashKey, nsISupports>
    nsProperties_HashBase;

class nsProperties final : public nsIProperties,
                           public nsIProperties153,
                           public nsProperties_HashBase {
 public:
  NS_DECL_ISUPPORTS
  NS_DECL_NSIPROPERTIES153
  NS_IMETHOD GetKeys(uint32_t* aCount, char*** aKeys) override;

  nsProperties() = default;

 private:
  ~nsProperties() = default;
};

#endif /* nsProperties_h_ */
