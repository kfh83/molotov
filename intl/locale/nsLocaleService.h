/* -*- Mode: C++; tab-width: 2; indent-tabs-mode: nil; c-basic-offset: 2 -*- */
/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef nsLocaleService_h__
#define nsLocaleService_h__

#include "nsCOMPtr.h"
#include "nsILocaleService.h"

class nsLocaleService final : public nsILocaleService {
 public:
  NS_DECL_THREADSAFE_ISUPPORTS
  NS_DECL_NSILOCALESERVICE

  nsLocaleService();

 private:
  ~nsLocaleService() = default;

  nsCOMPtr<nsILocale> mSystemLocale;
  nsCOMPtr<nsILocale> mApplicationLocale;
};

#endif
