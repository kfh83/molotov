/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef nsPackageKitService_h_
#define nsPackageKitService_h_

#include "nsIPackageKitService.h"

class nsPackageKitService final : public nsIPackageKitService {
 public:
  NS_DECL_ISUPPORTS
  NS_DECL_NSIPACKAGEKITSERVICE

 private:
  ~nsPackageKitService() = default;
};

#endif
