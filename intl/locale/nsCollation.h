/* -*- Mode: C++; tab-width: 2; indent-tabs-mode: nil; c-basic-offset: 2 -*- */
/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef nsCollation_h__
#define nsCollation_h__

#include "mozilla/UniquePtr.h"
#include "mozilla/intl/Collator.h"
#include "nsCOMPtr.h"
#include "nsString.h"
#include "nsICollation.h"

class nsCollationFactory final : public nsICollationFactory {
  ~nsCollationFactory() = default;

 public:
  NS_DECL_ISUPPORTS
  NS_DECL_NSICOLLATIONFACTORY

  nsCollationFactory() = default;
};

// CompareString is defined in the class body: <windows.h> maps that name to
// CompareStringW, and the declaration and definition must see the same macro
// state.
class nsCollation final : public nsICollation {
 public:
  NS_DECL_ISUPPORTS

  nsCollation() = default;

  NS_IMETHOD Initialize(nsILocale* aLocale) override;

  NS_IMETHOD CompareString(int32_t aStrength, const nsAString& aString1,
                           const nsAString& aString2,
                           int32_t* aResult) override {
    return CompareStrings(aStrength, aString1, aString2, aResult);
  }

  NS_IMETHOD AllocateRawSortKey(int32_t aStrength, const nsAString& aStringIn,
                                uint8_t** aKey, uint32_t* aOutLen) override;

  NS_IMETHOD CompareRawSortKey(const uint8_t* aKey1, uint32_t aLen1,
                               const uint8_t* aKey2, uint32_t aLen2,
                               int32_t* aResult) override;

 private:
  ~nsCollation() = default;

  nsresult CompareStrings(int32_t aStrength, const nsAString& aString1,
                          const nsAString& aString2, int32_t* aResult);

  nsresult EnsureCollator(int32_t aStrength);

  static const int32_t kStrengthCount = 4;

  bool mInit = false;
  nsCString mLocale;
  mozilla::UniquePtr<mozilla::intl::Collator> mCollators[kStrengthCount];
};

#endif
