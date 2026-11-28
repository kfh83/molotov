/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef mozilla_EditorSpellCheck_h
#define mozilla_EditorSpellCheck_h

#include "mozilla/mozSpellChecker.h"  // for mozilla::CheckWordPromise
#include "nsCOMPtr.h"                 // for nsCOMPtr
#include "nsCycleCollectionParticipant.h"
#include "nsIEditorSpellCheck.h"  // for NS_DECL_NSIEDITORSPELLCHECK, etc
#include "nsISupportsImpl.h"
#include "nsString.h"  // for nsString
#include "nsTArray.h"  // for nsTArray
#include "nscore.h"    // for nsresult

class mozSpellChecker;
class nsIEditor;

namespace mozilla {

class DictionaryFetcher;
class EditorBase;

enum dictCompare {
  DICT_NORMAL_COMPARE,
  DICT_COMPARE_CASE_INSENSITIVE,
  DICT_COMPARE_DASHMATCH
};

class EditorSpellCheck final : public nsIEditorSpellCheck,
                               public nsIEditorSpellCheck153 {
  friend class DictionaryFetcher;

 public:
  EditorSpellCheck();

  NS_DECL_CYCLE_COLLECTING_ISUPPORTS
  NS_DECL_CYCLE_COLLECTION_CLASS_AMBIGUOUS(EditorSpellCheck,
                                           nsIEditorSpellCheck)

  NS_DECL_NSIEDITORSPELLCHECK153

  NS_IMETHOD InitSpellChecker(nsIEditor52* aEditor,
                              bool aEnableSelectionChecking,
                              nsIEditorSpellCheckCallback* aCallback) override;
  MOZ_CAN_RUN_SCRIPT_BOUNDARY NS_IMETHOD
  GetNextMisspelledWord(char16_t** aNextMisspelledWord) override;
  NS_IMETHOD GetSuggestedWord(char16_t** aSuggestedWord) override;
  NS_IMETHOD CheckCurrentWord(const char16_t* aSuggestedWord,
                              bool* aIsMisspelled) override;
  MOZ_CAN_RUN_SCRIPT_BOUNDARY NS_IMETHOD
  ReplaceWord(const char16_t* aMisspelledWord, const char16_t* aReplaceWord,
              bool aAllOccurrences) override;
  NS_IMETHOD IgnoreWordAllOccurrences(const char16_t* aWord) override;
  NS_IMETHOD GetPersonalDictionary() override;
  NS_IMETHOD GetPersonalDictionaryWord(char16_t** aDictionaryWord) override;
  NS_IMETHOD AddWordToDictionary(const char16_t* aWord) override;
  NS_IMETHOD RemoveWordFromDictionary(const char16_t* aWord) override;
  NS_IMETHOD GetDictionaryList(char16_t*** aDictionaryList,
                               uint32_t* aCount) override;
  NS_IMETHOD GetCurrentDictionary(nsAString& aDictionary) override;
  NS_IMETHOD SetCurrentDictionary(const nsAString& aDictionary) override;
  NS_IMETHOD SetFilter(nsITextServicesFilter* aFilter) override;
  NS_IMETHOD CheckCurrentWordNoSuggest(const char16_t* aSuggestedWord,
                                       bool* aIsMisspelled) override;

  mozSpellChecker* GetSpellChecker();

  /**
   * Like CheckCurrentWord, checks the word you give it, returning true via
   * promise if it's misspelled.
   * This is faster than CheckCurrentWord because it does not compute
   * any suggestions.
   *
   * Watch out: this does not clear any suggestions left over from previous
   * calls to CheckCurrentWord, so there may be suggestions, but they will be
   * invalid.
   */
  RefPtr<mozilla::CheckWordPromise> CheckCurrentWordsNoSuggest(
      const nsTArray<nsString>& aSuggestedWords);

 protected:
  virtual ~EditorSpellCheck();

  RefPtr<mozSpellChecker> mSpellChecker;
  RefPtr<EditorBase> mEditor;

  nsTArray<nsString> mSuggestedWordList;

  nsTArray<nsString> mDictionaryList;
  int32_t mDictionaryIndex = 0;

  nsTArray<nsCString> mPreferredLangs;

  uint32_t mTxtSrvFilterType;
  int32_t mSuggestedWordIndex;
  uint32_t mDictionaryFetcherGroup;

  bool mUpdateDictionaryRunning;

  nsresult DeleteSuggestedWordList();

  // Records aDictionaries as the user's choice (content prefs, the
  // spellchecker.dictionary pref or the mail document language).
  void StoreUserDictionaries(const nsTArray<nsCString>& aDictionaries);

  bool BuildDictionaryList(const nsACString& aDictName,
                           const nsTArray<nsCString>& aDictList,
                           enum dictCompare aCompareType,
                           nsTArray<nsCString>& aOutList);

  nsresult DictionaryFetched(DictionaryFetcher* aFetchState);

  void SetDictionarySucceeded(DictionaryFetcher* aFetcher);
  void SetFallbackDictionary(DictionaryFetcher* aFetcher);

 public:
  void BeginUpdateDictionary() { mUpdateDictionaryRunning = true; }
  void EndUpdateDictionary() { mUpdateDictionaryRunning = false; }
};

}  // namespace mozilla

#endif  // mozilla_EditorSpellCheck_h
