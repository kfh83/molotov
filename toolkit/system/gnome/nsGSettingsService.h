/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef nsGSettingsService_h_
#define nsGSettingsService_h_

#include "nsIGSettingsService.h"

class nsGSettingsService final : public nsIGSettingsService {
 public:
  NS_DECL_ISUPPORTS
  NS_DECL_NSIGSETTINGSSERVICE

 private:
  ~nsGSettingsService() = default;
};

#endif
