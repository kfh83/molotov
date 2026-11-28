/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef _nsFormFillController_
#define _nsFormFillController_

#include "mozilla/TimeStamp.h"
#include "mozilla/dom/Promise.h"
#include "nsIFormFillController.h"
#include "nsIAutoCompleteInput.h"
#include "nsIAutoCompleteSearch.h"
#include "nsIAutoCompleteController.h"
#include "nsIAutoCompletePopup.h"
#include "nsIDOMEventListener.h"
#include "nsCOMPtr.h"
#include "nsCOMArray.h"
#include "nsStubMutationObserver.h"
#include "nsTHashMap.h"
#include "nsInterfaceHashtable.h"
#include "nsIDocShell.h"
#include "nsIMutationObserver.h"
#include "nsIObserver.h"
#include "nsCycleCollectionParticipant.h"

class nsFormHistory;
class nsINode;
class nsIDOMEvent;
class nsIDOMHTMLInputElement;

namespace mozilla {
class CancelableRunnable;
class ErrorResult;
namespace dom {
class EventTarget;
class Element;
}  // namespace dom
}  // namespace mozilla

class nsFormFillController final : public nsIFormFillController,
                                   public nsIFormFillController153,
                                   public nsIAutoCompleteInput,
                                   public nsIAutoCompleteInput153,
                                   public nsIAutoCompleteSearch,
                                   public nsIFormFillCompleteObserver,
                                   public nsIDOMEventListener153,
                                   public nsIObserver,
                                   public nsMultiMutationObserver {
 public:
  NS_DECL_CYCLE_COLLECTING_ISUPPORTS
  NS_DECL_NSIFORMFILLCONTROLLER153
  NS_DECL_NSIAUTOCOMPLETESEARCH
  NS_DECL_NSIAUTOCOMPLETEINPUT153
  NS_DECL_NSIFORMFILLCOMPLETEOBSERVER
  NS_DECL_NSIDOMEVENTLISTENER153
  NS_DECL_NSIOBSERVER
  NS_DECL_NSIMUTATIONOBSERVER

  // nsIFormFillController (52)
  NS_IMETHOD GetFocusedInput(nsIDOMHTMLInputElement** aFocusedInput) override;
  NS_IMETHOD AttachToBrowser(nsIDocShell* aDocShell,
                             nsIAutoCompletePopup* aPopup) override;
  NS_IMETHOD DetachFromBrowser(nsIDocShell* aDocShell) override;
  NS_IMETHOD MarkAsLoginManagerField(nsIDOMHTMLInputElement* aInput) override;

  // nsIAutoCompleteInput (52)
  NS_IMETHOD GetShowCommentColumn(bool* aShowCommentColumn) override;
  NS_IMETHOD SetShowCommentColumn(bool aShowCommentColumn) override;
  NS_IMETHOD GetShowImageColumn(bool* aShowImageColumn) override;
  NS_IMETHOD SetShowImageColumn(bool aShowImageColumn) override;
  NS_IMETHOD SetTextValueWithReason(const nsAString& aTextValue,
                                    uint16_t aReason) override;
  NS_IMETHOD OnTextEntered(nsIDOMEvent* aEvent, bool* _retval) override;

  NS_DECL_CYCLE_COLLECTION_CLASS_AMBIGUOUS(nsFormFillController,
                                           nsIFormFillController)

  MOZ_CAN_RUN_SCRIPT nsresult Focus(mozilla::dom::Event* aEvent);
  MOZ_CAN_RUN_SCRIPT nsresult KeyDown(mozilla::dom::Event* aKeyEvent);
  MOZ_CAN_RUN_SCRIPT nsresult MouseDown(mozilla::dom::Event* aMouseEvent);

  nsFormFillController();

  static already_AddRefed<nsFormFillController> GetSingleton();

 protected:
  MOZ_CAN_RUN_SCRIPT virtual ~nsFormFillController();

  MOZ_CAN_RUN_SCRIPT
  void StartControllingInput(mozilla::dom::Element* aInput);
  MOZ_CAN_RUN_SCRIPT void StopControllingInput();

  bool IsFocusedInputControlled() const;

  MOZ_CAN_RUN_SCRIPT
  nsresult HandleFocus(mozilla::dom::Element* aElement);

  void AttachListeners(mozilla::dom::EventTarget* aEventTarget);

  /**
   * Checks that aElement is a type of element we want to fill, then calls
   * StartControllingInput on it.
   */
  MOZ_CAN_RUN_SCRIPT
  void MaybeStartControllingInput(mozilla::dom::Element* aElement);

  // clears the reference mRestartAfterAttributeChangeTask before running
  // MaybeStartControllingInput()
  MOZ_CAN_RUN_SCRIPT
  void MaybeStartControllingInputScheduled(mozilla::dom::Element* aElement);

  // cancels a scheduled AttributeChangeTask and clears the reference
  // mRestartAfterAttributeChangeTask
  MOZ_CAN_RUN_SCRIPT
  void MaybeCancelAttributeChangeTask();

  void MaybeObserveDataListMutations();

  MOZ_CAN_RUN_SCRIPT void RevalidateDataList();
  bool RowMatch(nsFormHistory* aHistory, uint32_t aIndex,
                const nsAString& aInputName, const nsAString& aInputValue);

  inline nsIDocShell153* GetDocShellForInput(mozilla::dom::Element* aInput);

  // Index in mDocShells of aDocShell or its nearest ancestor attached by 52's
  // attachToBrowser, or -1.
  int32_t GetIndexOfDocShell(nsIDocShell153* aDocShell);

  // Fires 52's trusted DOMAutoComplete event at the controlled element;
  // returns false if it was canceled.
  MOZ_CAN_RUN_SCRIPT bool DispatchAutoCompleteEvent();

  void MaybeRemoveMutationObserver(nsINode* aNode);

  void RemoveForDocument(mozilla::dom::Document* aDoc);

  bool IsTextControl(nsINode* aNode);

  MOZ_CAN_RUN_SCRIPT
  void WaitForPromise(bool showPopup);

  // members //////////////////////////////////////////

  nsCOMPtr<nsIAutoCompleteController> mController;
  mozilla::dom::Element* mControlledElement;
  RefPtr<mozilla::CancelableRunnable> mRestartAfterAttributeChangeTask;

  // mListNode is a <datalist> element which, is set, has the form fill
  // controller as a mutation observer for it.
  nsINode* mListNode;
  // The popup showing the results: a 52 popup attached with attachToBrowser,
  // or the AutoComplete actor.
  nsCOMPtr<nsIAutoCompletePopup> mFocusedPopup;
  // The popup that runs the searches: mFocusedPopup if it implements
  // nsIAutoCompletePopup153, else the AutoComplete actor.
  nsCOMPtr<nsIAutoCompletePopup153> mSearchPopup;

  // docShells and popups attached with 52's attachToBrowser.
  nsCOMArray<nsIDocShell153> mDocShells;
  nsCOMArray<nsIAutoCompletePopup> mPopups;

  // The observer passed to StartSearch. It will be notified when the search
  // is complete or the data from a datalist changes.
  nsCOMPtr<nsIAutoCompleteObserver> mLastListener;

  // This is cleared by StopSearch().
  nsString mLastSearchString;

  nsTHashMap<nsPtrHashKey<const nsINode>, bool> mAutoCompleteInputs;

  nsCOMArray<nsIFormFillFocusListener> mFocusListeners;

  RefPtr<mozilla::dom::Promise> mFocusPendingPromise;

  uint16_t mFocusAfterRightClickThreshold;
  uint32_t mTimeout;
  uint32_t mMinResultsForPopup;
  uint32_t mMaxRows;
  mozilla::TimeStamp mLastRightClickTimeStamp;
  bool mDisableAutoComplete;
  bool mCompleteDefaultIndex;
  bool mCompleteSelectedIndex;
  bool mForceComplete;
  bool mSuppressOnInput;
  bool mPasswordPopupAutomaticallyOpened;
  bool mAutoCompleteActive = false;
  bool mInvalidatePreviousResult = false;

 private:
  void GetName(mozilla::dom::Element* aInput, nsAString& aValue);
  void GetValue(mozilla::dom::Element* aInput, nsAString& aValue);
  mozilla::dom::Element* GetList(mozilla::dom::Element* aInput);
  bool HasBeenTypePassword(mozilla::dom::Element* aInput);
  bool ReadOnly(mozilla::dom::Element* aInput) const;
  uint32_t GetSelectionStartInternal(mozilla::dom::Element* aInput,
                                     mozilla::ErrorResult& aRv);
  uint32_t GetSelectionEndInternal(mozilla::dom::Element* aInput,
                                   mozilla::ErrorResult& aRv);

  MOZ_CAN_RUN_SCRIPT
  void SetSelectionRange(mozilla::dom::Element* aInput,
                         uint32_t aSelectionStart, uint32_t aSelectionEnd,
                         mozilla::ErrorResult& aRv);
  void SetUserInput(mozilla::dom::Element* aInput, const nsAString& aValue,
                    nsIPrincipal& aSubjectPrincipal);
  void EnablePreview(mozilla::dom::Element* aInput);
};

#endif  // _nsFormFillController_
