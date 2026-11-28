/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef nsHTTPSOnlyStreamListener_h_
#define nsHTTPSOnlyStreamListener_h_

#include "mozilla/TimeStamp.h"
#include "nsCOMPtr.h"
#include "nsIStreamListener.h"

class nsILoadInfo153;

/**
 * This event listener gets registered for requests that have been upgraded
 * using the HTTPS-only mode to log failed upgrades to the console.
 */
class nsHTTPSOnlyStreamListener : public nsIStreamListener153,
                                  public nsIStreamListener {
 public:
  // nsISupports methods
  NS_DECL_ISUPPORTS
  NS_DECL_NSIREQUESTOBSERVER153
  NS_DECL_NSISTREAMLISTENER153
  NS_DECL_NSISTREAMLISTENER_52_ADAPTER

  explicit nsHTTPSOnlyStreamListener(nsIStreamListener153* aListener,
                                     nsILoadInfo153* aLoadInfo);

 private:
  virtual ~nsHTTPSOnlyStreamListener() = default;

  /**
   * Records telemetry about the upgraded request.
   * @param aStatus Request object
   */
  void RecordUpgradeTelemetry(nsIRequest* request, nsresult aStatus);

  /**
   * Logs information to the console if the request failed.
   * @param request Request object
   * @param aStatus Status of request
   */
  void LogUpgradeFailure(nsIRequest* request, nsresult aStatus);

  nsCOMPtr<nsIStreamListener153> mListener;
  mozilla::TimeStamp mCreationStart;
};

#endif /* nsHTTPSOnlyStreamListener_h_ */
