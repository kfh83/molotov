/* -*- Mode: C++; tab-width: 2; indent-tabs-mode: nil; c-basic-offset: 2 -*- */
/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef nsLocale_h__
#define nsLocale_h__

#include "nsILocale.h"
#include "nsHashKeys.h"
#include "nsString.h"
#include "nsTHashMap.h"

class nsLocale final : public nsILocale {
 public:
  NS_DECL_THREADSAFE_ISUPPORTS
  NS_DECL_NSILOCALE

  nsLocale() = default;

  void AddCategory(const nsAString& aCategory, const nsAString& aValue);

 private:
  ~nsLocale() = default;

  nsTHashMap<nsStringHashKey, nsString> mCategories;
};

#endif
