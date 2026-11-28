/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

/*

   This is the focus manager for XUL documents.

*/

#ifndef nsXULCommandDispatcher_h_
#define nsXULCommandDispatcher_h_

#include "mozilla/RefPtr.h"
#include "nsCOMPtr.h"
#include "nsCycleCollectionParticipant.h"
#include "nsIDOMXULCommandDispatcher.h"
#include "nsString.h"
#include "nsTArray.h"
#include "nsWeakReference.h"

class nsPIDOMWindowOuter;
class nsPIWindowRoot;

namespace mozilla::dom {
class Document;
class Element;
}  // namespace mozilla::dom

class nsXULCommandDispatcher : public nsIDOMXULCommandDispatcher,
                               public nsIDOMXULCommandDispatcher153,
                               public nsSupportsWeakReference {
  using Document = mozilla::dom::Document;
  using Element = mozilla::dom::Element;

 public:
  explicit nsXULCommandDispatcher(Document* aDocument);

  // nsISupports
  NS_DECL_CYCLE_COLLECTING_ISUPPORTS
  NS_DECL_CYCLE_COLLECTION_CLASS_AMBIGUOUS(nsXULCommandDispatcher,
                                           nsIDOMXULCommandDispatcher)

  // nsIDOMXULCommandDispatcher153 interface
  NS_DECL_NSIDOMXULCOMMANDDISPATCHER153

  // nsIDOMXULCommandDispatcher (52) members whose signatures differ from the
  // 153 ones; the others serve both vtables.
  NS_IMETHOD GetFocusedElement(nsIDOMElement** aFocusedElement) override;
  NS_IMETHOD SetFocusedElement(nsIDOMElement* aFocusedElement) override;
  NS_IMETHOD AddCommandUpdater(nsIDOMElement* aUpdater,
                               const nsAString& aEvents,
                               const nsAString& aTargets) override;
  NS_IMETHOD RemoveCommandUpdater(nsIDOMElement* aUpdater) override;
  NS_IMETHOD AdvanceFocusIntoSubtree(nsIDOMElement* aElt) override;
  NS_IMETHOD GetSuppressFocusScroll(bool* aSuppressFocusScroll) override;
  NS_IMETHOD SetSuppressFocusScroll(bool aSuppressFocusScroll) override;

  void Disconnect();

 protected:
  virtual ~nsXULCommandDispatcher();

  already_AddRefed<nsPIWindowRoot> GetWindowRoot();

  Element* GetRootFocusedContentAndWindow(nsPIDOMWindowOuter** aWindow);
  nsresult MoveFocusIntoSubtree(Element*, bool aForward);

  RefPtr<Document> mDocument;

  class Updater {
   public:
    Updater(Element* aElement, const nsAString& aEvents,
            const nsAString& aTargets)
        : mElement(aElement),
          mEvents(aEvents),
          mTargets(aTargets),
          mNext(nullptr) {}

    RefPtr<Element> mElement;
    nsString mEvents;
    nsString mTargets;
    Updater* mNext;
  };

  Updater* mUpdaters;

  bool Matches(const nsString& aList, const nsAString& aElement);

  bool mLocked;
  nsTArray<nsString> mPendingUpdates;
};

#endif  // nsXULCommandDispatcher_h_
