/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef nsAlertsService_h_
#define nsAlertsService_h_

#include "nsIAlertsService.h"
#include "nsAlertsUtils.h"
#include "nsCOMPtr.h"

class nsAlertsService : public nsIAlertsService,
                        public nsIAlertsService153,
                        public nsIAlertsDoNotDisturb,
                        public nsIAlertsDoNotDisturb153,
                        public nsIObserver {
 public:
  NS_DECL_NSIALERTSDONOTDISTURB153
  NS_DECL_NSIALERTSSERVICE153
  NS_DECL_NSIALERTSSERVICE52_ADAPTERS
  NS_DECL_NSIOBSERVER
  NS_DECL_ISUPPORTS

  nsAlertsService();

  nsresult Init();

  // Shows the alert through the system or XUL backend, once its image (if
  // any) is known.
  nsresult ShowAlertNow(nsIAlertNotification* aAlert,
                        nsIObserver* aAlertListener);

 protected:
  virtual ~nsAlertsService();

  bool ShouldShowAlert();
  already_AddRefed<nsIAlertsDoNotDisturb153> GetDNDBackend();
  nsCOMPtr<nsIAlertsService153> mBackend;
};

#endif /* nsAlertsService_h_ */
