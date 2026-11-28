/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef GeckoViewExternalAppService_h_
#define GeckoViewExternalAppService_h_

#include "nsIExternalHelperAppService.h"
#include "mozilla/StaticPtr.h"

class GeckoViewExternalAppService : public nsIExternalHelperAppService,
                                    public nsIExternalHelperAppService153 {
 public:
  NS_DECL_ISUPPORTS
  NS_DECL_NSIEXTERNALHELPERAPPSERVICE153

  // nsIExternalHelperAppService (52): takes a request instead of a channel.
  NS_IMETHOD DoContent(const nsACString& aMimeContentType,
                       nsIRequest* aRequest,
                       nsIInterfaceRequestor* aContentContext, bool aForceSave,
                       nsIInterfaceRequestor* aWindowContext,
                       nsIStreamListener** _retval) override;

  GeckoViewExternalAppService();

  static already_AddRefed<GeckoViewExternalAppService> GetSingleton();

 private:
  virtual ~GeckoViewExternalAppService() {}
  static mozilla::StaticRefPtr<GeckoViewExternalAppService> sService;
};

#endif
