/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef mozEnglishWordUtils_h_
#define mozEnglishWordUtils_h_

#include "nsCOMPtr.h"
#include "nsString.h"
#include "mozISpellI18NUtil.h"

#include "mozITXTToHTMLConv.h"
#include "nsCycleCollectionParticipant.h"

class mozEnglishWordUtils final : public mozISpellI18NUtil {
 public:
  NS_DECL_CYCLE_COLLECTING_ISUPPORTS
  NS_DECL_CYCLE_COLLECTION_CLASS(mozEnglishWordUtils)

  NS_IMETHOD GetLanguage(char16_t** aLanguage) override;
  NS_IMETHOD GetRootForm(const char16_t* aWord, uint32_t aType,
                         char16_t*** aWords, uint32_t* aCount) override;
  NS_IMETHOD FromRootForm(const char16_t* aWord, const char16_t** aIwords,
                          uint32_t aIcount, char16_t*** aOwords,
                          uint32_t* aOcount) override;
  NS_IMETHOD FindNextWord(const char16_t* aWord, uint32_t aLength,
                          uint32_t aOffset, int32_t* aBegin,
                          int32_t* aEnd) override;

  mozEnglishWordUtils();

  /**
   * Given a unicode string and an offset, find the beginning and end of the
   * next word. Return false, begin and end are -1 if there are no words
   * remaining in the string. This should really be folded into the
   * Line/WordBreaker.
   */
  bool FindNextWord(const nsAString& aWord, uint32_t offset, int32_t* begin,
                    int32_t* end);

 protected:
  virtual ~mozEnglishWordUtils();

  static bool ucIsAlpha(char16_t aChar);

  enum myspCapitalization { NoCap, InitCap, AllCap, HuhCap };
  static myspCapitalization captype(const nsString& aWord);

  nsCOMPtr<mozITXTToHTMLConv>
      mURLDetector;  // used to detect urls so the spell checker can skip them.
};

#endif
