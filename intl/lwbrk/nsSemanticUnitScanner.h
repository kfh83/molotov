/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef nsSemanticUnitScanner_h__
#define nsSemanticUnitScanner_h__

#include "nsISemanticUnitScanner.h"

class nsSemanticUnitScanner final : public nsISemanticUnitScanner {
 public:
  NS_DECL_ISUPPORTS
  NS_DECL_NSISEMANTICUNITSCANNER

  nsSemanticUnitScanner() = default;

 private:
  ~nsSemanticUnitScanner() = default;
};

#endif
