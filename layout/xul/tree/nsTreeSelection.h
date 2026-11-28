/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef nsTreeSelection_h_
#define nsTreeSelection_h_

#include "XULTreeElement.h"
#include "nsCycleCollectionParticipant.h"
#include "nsITimer.h"
#include "nsITreeSelection.h"

class nsITreeBoxObject;
class nsITreeColumn;
class nsTreeColumn;
struct nsTreeRange;

class nsTreeSelection final : public nsINativeTreeSelection,
                              public nsITreeSelection153 {
 public:
  explicit nsTreeSelection(mozilla::dom::XULTreeElement* aTree);

  NS_DECL_CYCLE_COLLECTING_ISUPPORTS
  NS_DECL_CYCLE_COLLECTION_CLASS_AMBIGUOUS(nsTreeSelection,
                                           nsINativeTreeSelection)
  NS_DECL_NSITREESELECTION153

  // The nsITreeSelection members that nsITreeSelection153 lacks or types
  // differently.
  NS_IMETHOD GetTree(nsITreeBoxObject** aTree) override;
  NS_IMETHOD SetTree(nsITreeBoxObject* aTree) override;
  NS_IMETHOD InvertSelection() override;
  NS_IMETHOD GetCurrentColumn(nsITreeColumn** aCurrentColumn) override;
  NS_IMETHOD SetCurrentColumn(nsITreeColumn* aCurrentColumn) override;

  // nsINativeTreeSelection: Untrusted code can use us
  NS_IMETHOD EnsureNative() override { return NS_OK; }

  friend struct nsTreeRange;

 protected:
  ~nsTreeSelection();

  nsresult FireOnSelectHandler();
  static void SelectCallback(nsITimer* aTimer, void* aClosure);

 protected:
  // The tree will hold on to us through the view and let go when it dies.
  RefPtr<mozilla::dom::XULTreeElement> mTree;

  bool mSuppressed;       // Whether or not we should be firing onselect events.
  int32_t mCurrentIndex;  // The item to draw the rect around. The last one
                          // clicked, etc.
  int32_t mShiftSelectPivot;  // Used when multiple SHIFT+selects are performed
                              // to pivot on.

  nsTreeRange* mFirstRange;  // Our list of ranges.

  nsCOMPtr<nsITimer> mSelectTimer;

  nsCOMPtr<nsITreeColumn> mCurrentColumn;
};

nsresult NS_NewTreeSelection(mozilla::dom::XULTreeElement* aTree,
                             nsITreeSelection153** aResult);

#endif
