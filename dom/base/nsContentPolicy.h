/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef _nsContentPolicy_h_
#define _nsContentPolicy_h_

#include "nsCategoryCache.h"
#include "nsIContentPolicy.h"

class nsILoadInfo153;

/*
 * Implementation of the "@mozilla.org/layout/content-policy;1" contract.
 */

class nsContentPolicy : public nsIContentPolicy, public nsIContentPolicy153 {
 public:
  NS_DECL_ISUPPORTS
  NS_DECL_NSICONTENTPOLICY
  NS_DECL_NSICONTENTPOLICY153

  nsContentPolicy();

 protected:
  virtual ~nsContentPolicy();

 private:
  // Array of policies. Entries implement nsIContentPolicy153 or, for 52
  // chrome and add-ons, only the 52 nsIContentPolicy.
  nsCategoryCache<nsISupports> mPolicies;

  // Helper method that applies ShouldLoad (aShouldLoad) or ShouldProcess
  // across all policies in mPolicies with the given parameters
  nsresult CheckPolicy(bool aShouldLoad, nsIURI* aURI,
                       nsILoadInfo153* aLoadInfo, int16_t* decision);
};

nsresult NS_NewContentPolicy(nsIContentPolicy** aResult);

#endif /* _nsContentPolicy_h_ */
