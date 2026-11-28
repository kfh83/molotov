/* -*- Mode: C++; tab-width: 2; indent-tabs-mode: nil; c-basic-offset: 2 -*- */
/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef nsScriptableDateFormat_h__
#define nsScriptableDateFormat_h__

#include "nsIScriptableDateFormat.h"

class nsScriptableDateFormat final : public nsIScriptableDateFormat {
 public:
  NS_DECL_ISUPPORTS
  NS_DECL_NSISCRIPTABLEDATEFORMAT

  nsScriptableDateFormat() = default;

 private:
  ~nsScriptableDateFormat() = default;
};

#endif
