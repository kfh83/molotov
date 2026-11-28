/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef _xpcAccessiblePivot_H_
#define _xpcAccessiblePivot_H_

#include "nsIAccessiblePivot.h"

#include "Accessible.h"
#include "nsCOMPtr.h"
#include "nsCycleCollectionParticipant.h"
#include "nsTObserverArray.h"
#include "xpcAccessible.h"

namespace mozilla::a11y {

class RuleCache52;

/**
 * Class represents an accessible pivot. The Firefox 52 interface keeps a
 * position and notifies observers when it moves; the 153 one is stateless.
 */
class xpcAccessiblePivot final : public nsIAccessiblePivot,
                                 public nsIAccessiblePivot153 {
 public:
  explicit xpcAccessiblePivot(nsIAccessible* aRoot);

  xpcAccessiblePivot() = delete;
  xpcAccessiblePivot(const xpcAccessiblePivot&) = delete;
  void operator=(const xpcAccessiblePivot&) = delete;

  NS_DECL_CYCLE_COLLECTING_ISUPPORTS
  NS_DECL_CYCLE_COLLECTION_CLASS_AMBIGUOUS(xpcAccessiblePivot,
                                           nsIAccessiblePivot)

  NS_DECL_NSIACCESSIBLEPIVOT
  NS_DECL_NSIACCESSIBLEPIVOT153

 private:
  ~xpcAccessiblePivot();

  Accessible* Root() { return mRoot ? GenericFromXPC(mRoot) : nullptr; }

  Accessible* Position() {
    return mPosition ? GenericFromXPC(mPosition) : nullptr;
  }

  /*
   * The root, or the modal root if one is set.
   */
  Accessible* GetActiveRoot();

  bool IsDescendantOf(Accessible* aAccessible, Accessible* aAncestor);

  /*
   * Move the position to the given accessible, reset the text offsets and
   * notify the observers; return true if the position changed.
   */
  bool MovePivotInternal(Accessible* aPosition, PivotMoveReason aReason,
                         bool aIsFromUserInput);

  Accessible* AdjustStartPosition(Accessible* aAccessible, RuleCache52& aCache,
                                  uint16_t* aFilterResult, nsresult* aResult);

  Accessible* SearchBackward(Accessible* aAccessible,
                             nsIAccessibleTraversalRule* aRule,
                             bool aSearchCurrent, nsresult* aResult);

  Accessible* SearchForward(Accessible* aAccessible,
                            nsIAccessibleTraversalRule* aRule,
                            bool aSearchCurrent, nsresult* aResult);

  Accessible* SearchForText(Accessible* aAccessible, bool aBackward);

  bool NotifyOfPivotChange(Accessible* aOldPosition, int32_t aOldStart,
                           int32_t aOldEnd, PivotMoveReason aReason,
                           bool aIsFromUserInput);

  /*
   * The root accessible.
   */
  RefPtr<nsIAccessible> mRoot;

  /*
   * The temporary modal root accessible, the current position and the text
   * range within it (-1 when unset) of the Firefox 52 interface.
   */
  nsCOMPtr<nsIAccessible> mModalRoot;
  nsCOMPtr<nsIAccessible> mPosition;
  int32_t mStartOffset;
  int32_t mEndOffset;

  nsTObserverArray<nsCOMPtr<nsIAccessiblePivotObserver>> mObservers;
};

}  // namespace mozilla::a11y

#endif
