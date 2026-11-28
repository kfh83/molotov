/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef nsStatusReporterManager_h__
#define nsStatusReporterManager_h__

#include "nsIStatusReporter.h"
#include "nsCOMArray.h"

class nsStatusReporterManager final : public nsIStatusReporterManager {
 public:
  NS_DECL_ISUPPORTS
  NS_DECL_NSISTATUSREPORTERMANAGER

  nsStatusReporterManager() = default;

 private:
  nsCOMArray<nsIStatusReporter> mReporters;

  ~nsStatusReporterManager() = default;
};

#endif  // nsStatusReporterManager_h__
