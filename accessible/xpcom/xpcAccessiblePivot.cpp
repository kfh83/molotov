/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "xpcAccessiblePivot.h"
#include "xpcAccessible52.h"
#include "xpcAccessibleDocument.h"
#include "xpcAccEvents.h"
#include "nsCoreUtils.h"

#include "ARIAMap.h"
#include "HyperTextAccessibleBase.h"
#include "LocalAccessible-inl.h"
#include "nsIAccessibleText.h"
#include "nsIClassInfoImpl.h"
#include "nsIFrame.h"
#include "nsStyleStruct.h"
#include "Pivot.h"
#include "States.h"

using namespace mozilla;
using namespace mozilla::a11y;

using mozilla::DebugOnly;

/**
 * An object that stores a given traversal rule during the pivot movement.
 */
class xpcPivotRule : public PivotRule {
 public:
  explicit xpcPivotRule(nsIAccessibleTraversalRule* aRule) : mRule(aRule) {}
  ~xpcPivotRule() = default;

  virtual uint16_t Match(Accessible* aAcc) override;

 private:
  nsCOMPtr<nsIAccessibleTraversalRule> mRule;
};

namespace mozilla::a11y {

/**
 * Stores a Firefox 52 traversal rule, its pre-filter and the roles it matches
 * during a movement of the 52 pivot.
 */
class RuleCache52 {
 public:
  explicit RuleCache52(nsIAccessibleTraversalRule* aRule)
      : mRule(aRule),
        mAcceptRoles(nullptr),
        mAcceptRolesLength(0),
        mPreFilter(0) {}
  ~RuleCache52() { free(mAcceptRoles); }

  nsresult ApplyFilter(Accessible* aAccessible, uint16_t* aResult);

 private:
  nsCOMPtr<nsIAccessibleTraversalRule> mRule;
  uint32_t* mAcceptRoles;
  uint32_t mAcceptRolesLength;
  uint32_t mPreFilter;
};

}  // namespace mozilla::a11y

static bool IsDefunct52(Accessible* aAccessible) {
  LocalAccessible* local = aAccessible->AsLocal();
  return local && local->IsDefunct();
}

#define XPCACCESSIBLEPIVOT_CID                      \
  {0xc6eb3e90,                                      \
   0x5616,                                          \
   0x44d7,                                          \
   {0x99, 0x82, 0x77, 0x14, 0x2c, 0x22, 0xd8, 0x86}}

////////////////////////////////////////////////////////////////////////////////
// xpcAccessiblePivot

xpcAccessiblePivot::xpcAccessiblePivot(nsIAccessible* aRoot)
    : mRoot(aRoot), mStartOffset(-1), mEndOffset(-1) {
  NS_ASSERTION(aRoot, "A root accessible is required");
}

xpcAccessiblePivot::~xpcAccessiblePivot() = default;

////////////////////////////////////////////////////////////////////////////////
// nsISupports

NS_IMPL_CYCLE_COLLECTION(xpcAccessiblePivot, mRoot, mModalRoot, mPosition,
                         mObservers)

NS_IMPL_CLASSINFO(xpcAccessiblePivot, nullptr, 0, XPCACCESSIBLEPIVOT_CID)
NS_IMPL_CI_INTERFACE_GETTER(xpcAccessiblePivot, nsIAccessiblePivot,
                            nsIAccessiblePivot153)

NS_INTERFACE_MAP_BEGIN_CYCLE_COLLECTION(xpcAccessiblePivot)
  NS_INTERFACE_MAP_ENTRY(nsIAccessiblePivot)
  NS_INTERFACE_MAP_ENTRY(nsIAccessiblePivot153)
  NS_INTERFACE_MAP_ENTRY_AMBIGUOUS(nsISupports, nsIAccessiblePivot)
  NS_IMPL_QUERY_CLASSINFO(xpcAccessiblePivot)
NS_INTERFACE_MAP_END

NS_IMPL_CYCLE_COLLECTING_ADDREF(xpcAccessiblePivot)
NS_IMPL_CYCLE_COLLECTING_RELEASE(xpcAccessiblePivot)

////////////////////////////////////////////////////////////////////////////////
// nsIAccessiblePivot

NS_IMETHODIMP
xpcAccessiblePivot::GetRoot(nsIAccessible** aRoot) {
  NS_ENSURE_ARG_POINTER(aRoot);

  NS_IF_ADDREF(*aRoot = mRoot);

  return NS_OK;
}

NS_IMETHODIMP
xpcAccessiblePivot::GetPosition(nsIAccessible** aPosition) {
  NS_ENSURE_ARG_POINTER(aPosition);

  NS_IF_ADDREF(*aPosition = ToXPC(Position()));

  return NS_OK;
}

NS_IMETHODIMP
xpcAccessiblePivot::SetPosition(nsIAccessible* aPosition) {
  Accessible* position = nullptr;

  if (aPosition) {
    position = GenericFromXPC(aPosition);
    if (!position || !IsDescendantOf(position, GetActiveRoot())) {
      return NS_ERROR_INVALID_ARG;
    }
  }

  nsCOMPtr<nsIAccessible> oldPosition = mPosition.forget();
  mPosition = ToXPC(position);
  int32_t oldStart = mStartOffset, oldEnd = mEndOffset;
  mStartOffset = mEndOffset = -1;
  NotifyOfPivotChange(oldPosition ? GenericFromXPC(oldPosition) : nullptr,
                      oldStart, oldEnd, nsIAccessiblePivot::REASON_NONE, false);

  return NS_OK;
}

NS_IMETHODIMP
xpcAccessiblePivot::GetModalRoot(nsIAccessible** aModalRoot) {
  NS_ENSURE_ARG_POINTER(aModalRoot);

  NS_IF_ADDREF(*aModalRoot =
                   mModalRoot ? ToXPC(GenericFromXPC(mModalRoot)) : nullptr);

  return NS_OK;
}

NS_IMETHODIMP
xpcAccessiblePivot::SetModalRoot(nsIAccessible* aModalRoot) {
  Accessible* modalRoot = nullptr;

  if (aModalRoot) {
    modalRoot = GenericFromXPC(aModalRoot);
    if (!modalRoot || !IsDescendantOf(modalRoot, Root())) {
      return NS_ERROR_INVALID_ARG;
    }
  }

  mModalRoot = ToXPC(modalRoot);
  return NS_OK;
}

NS_IMETHODIMP
xpcAccessiblePivot::GetStartOffset(int32_t* aStartOffset) {
  NS_ENSURE_ARG_POINTER(aStartOffset);

  *aStartOffset = mStartOffset;

  return NS_OK;
}

NS_IMETHODIMP
xpcAccessiblePivot::GetEndOffset(int32_t* aEndOffset) {
  NS_ENSURE_ARG_POINTER(aEndOffset);

  *aEndOffset = mEndOffset;

  return NS_OK;
}

NS_IMETHODIMP
xpcAccessiblePivot::SetTextRange(nsIAccessibleText* aTextAccessible,
                                 int32_t aStartOffset, int32_t aEndOffset,
                                 bool aIsFromUserInput, uint8_t aArgc) {
  NS_ENSURE_ARG(aTextAccessible);

  // Check that start offset is smaller than end offset, and that if a value is
  // smaller than 0, both should be -1.
  NS_ENSURE_TRUE(
      aStartOffset <= aEndOffset &&
          (aStartOffset >= 0 || (aStartOffset != -1 && aEndOffset != -1)),
      NS_ERROR_INVALID_ARG);

  nsCOMPtr<nsIAccessible> xpcAcc = do_QueryInterface(aTextAccessible);
  NS_ENSURE_ARG(xpcAcc);

  Accessible* acc = GenericFromXPC(xpcAcc);
  NS_ENSURE_ARG(acc);

  HyperTextAccessibleBase* text = acc->AsHyperTextBase();
  if (!text || !IsDescendantOf(acc, GetActiveRoot())) {
    return NS_ERROR_INVALID_ARG;
  }

  // Make sure the given offsets don't exceed the character count.
  if (aEndOffset > static_cast<int32_t>(text->CharacterCount())) {
    return NS_ERROR_FAILURE;
  }

  int32_t oldStart = mStartOffset, oldEnd = mEndOffset;
  mStartOffset = aStartOffset;
  mEndOffset = aEndOffset;

  nsCOMPtr<nsIAccessible> oldPosition = mPosition.forget();
  mPosition = xpcAcc;
  NotifyOfPivotChange(oldPosition ? GenericFromXPC(oldPosition) : nullptr,
                      oldStart, oldEnd, nsIAccessiblePivot::REASON_TEXT,
                      (aArgc > 0) ? aIsFromUserInput : true);

  return NS_OK;
}

NS_IMETHODIMP
xpcAccessiblePivot::MoveNext(nsIAccessibleTraversalRule* aRule,
                             nsIAccessible* aAnchor, bool aIncludeStart,
                             bool aIsFromUserInput, uint8_t aArgc,
                             bool* aResult) {
  NS_ENSURE_ARG(aResult);
  NS_ENSURE_ARG(aRule);
  *aResult = false;

  Accessible* anchor = Position();
  if (aArgc > 0 && aAnchor) {
    anchor = GenericFromXPC(aAnchor);
  }

  if (anchor &&
      (IsDefunct52(anchor) || !IsDescendantOf(anchor, GetActiveRoot()))) {
    return NS_ERROR_NOT_IN_TREE;
  }

  nsresult rv = NS_OK;
  Accessible* accessible =
      SearchForward(anchor, aRule, (aArgc > 1) ? aIncludeStart : false, &rv);
  NS_ENSURE_SUCCESS(rv, rv);

  if (accessible) {
    *aResult =
        MovePivotInternal(accessible, nsIAccessiblePivot::REASON_NEXT,
                          (aArgc > 2) ? aIsFromUserInput : true);
  }

  return NS_OK;
}

NS_IMETHODIMP
xpcAccessiblePivot::MovePrevious(nsIAccessibleTraversalRule* aRule,
                                 nsIAccessible* aAnchor, bool aIncludeStart,
                                 bool aIsFromUserInput, uint8_t aArgc,
                                 bool* aResult) {
  NS_ENSURE_ARG(aResult);
  NS_ENSURE_ARG(aRule);
  *aResult = false;

  Accessible* anchor = Position();
  if (aArgc > 0 && aAnchor) {
    anchor = GenericFromXPC(aAnchor);
  }

  if (anchor &&
      (IsDefunct52(anchor) || !IsDescendantOf(anchor, GetActiveRoot()))) {
    return NS_ERROR_NOT_IN_TREE;
  }

  nsresult rv = NS_OK;
  Accessible* accessible =
      SearchBackward(anchor, aRule, (aArgc > 1) ? aIncludeStart : false, &rv);
  NS_ENSURE_SUCCESS(rv, rv);

  if (accessible) {
    *aResult =
        MovePivotInternal(accessible, nsIAccessiblePivot::REASON_PREV,
                          (aArgc > 2) ? aIsFromUserInput : true);
  }

  return NS_OK;
}

NS_IMETHODIMP
xpcAccessiblePivot::MoveFirst(nsIAccessibleTraversalRule* aRule,
                              bool aIsFromUserInput, uint8_t aArgc,
                              bool* aResult) {
  NS_ENSURE_ARG(aResult);
  NS_ENSURE_ARG(aRule);

  Accessible* root = GetActiveRoot();
  NS_ENSURE_TRUE(root && !IsDefunct52(root), NS_ERROR_NOT_IN_TREE);

  nsresult rv = NS_OK;
  Accessible* accessible = SearchForward(root, aRule, true, &rv);
  NS_ENSURE_SUCCESS(rv, rv);

  if (accessible) {
    *aResult =
        MovePivotInternal(accessible, nsIAccessiblePivot::REASON_FIRST,
                          (aArgc > 0) ? aIsFromUserInput : true);
  }

  return NS_OK;
}

NS_IMETHODIMP
xpcAccessiblePivot::MoveLast(nsIAccessibleTraversalRule* aRule,
                             bool aIsFromUserInput, uint8_t aArgc,
                             bool* aResult) {
  NS_ENSURE_ARG(aResult);
  NS_ENSURE_ARG(aRule);

  Accessible* root = GetActiveRoot();
  NS_ENSURE_TRUE(root && !IsDefunct52(root), NS_ERROR_NOT_IN_TREE);

  *aResult = false;
  nsresult rv = NS_OK;
  Accessible* lastAccessible = root;

  // First go to the last accessible in pre-order
  while (lastAccessible->HasChildren()) {
    lastAccessible = lastAccessible->LastChild();
  }

  // Search backwards from last accessible and find the last occurrence in the
  // doc
  Accessible* accessible = SearchBackward(lastAccessible, aRule, true, &rv);
  NS_ENSURE_SUCCESS(rv, rv);

  if (accessible) {
    *aResult =
        MovePivotInternal(accessible, nsIAccessiblePivot::REASON_LAST,
                          (aArgc > 0) ? aIsFromUserInput : true);
  }

  return NS_OK;
}

NS_IMETHODIMP
xpcAccessiblePivot::MoveNextByText(TextBoundaryType aBoundary,
                                   bool aIsFromUserInput, uint8_t aArgc,
                                   bool* aResult) {
  NS_ENSURE_ARG(aResult);

  *aResult = false;

  int32_t tempStart = mStartOffset, tempEnd = mEndOffset;
  Accessible* tempPosition = Position();
  Accessible* root = GetActiveRoot();
  if (!tempPosition) {
    return NS_OK;
  }
  while (true) {
    Accessible* curPosition = tempPosition;
    HyperTextAccessibleBase* text = nullptr;
    // Find the nearest text node using a preorder traversal starting from
    // the current node.
    if (!(text = tempPosition->AsHyperTextBase())) {
      Accessible* found = SearchForText(tempPosition, false);
      if (!found) {
        return NS_OK;
      }
      if (found != curPosition) {
        tempStart = tempEnd = -1;
      }
      tempPosition = found;
      text = found->AsHyperTextBase();
    }

    // If the search led to the parent of the node we started on (e.g. when
    // starting on a text leaf), start the text movement from the end of that
    // node, otherwise we just default to 0.
    if (tempEnd == -1) {
      tempEnd = tempPosition == curPosition->Parent()
                    ? text->GetChildOffset(curPosition)
                    : 0;
    }

    // If there's no more text on the current node, try to find the next text
    // node; if there isn't one, bail out.
    if (tempEnd == static_cast<int32_t>(text->CharacterCount())) {
      if (tempPosition == root) {
        return NS_OK;
      }

      // If we're currently sitting on a link, try move to either the next
      // sibling or the parent, whichever is closer to the current end
      // offset. Otherwise, do a forward search for the next node to land on
      // (we don't do this in the first case because we don't want to go to
      // the subtree).
      Accessible* sibling = tempPosition->NextSibling();
      if (tempPosition->IsLink()) {
        if (sibling && sibling->IsLink()) {
          tempStart = tempEnd = -1;
          tempPosition = sibling;
        } else {
          tempStart = tempPosition->StartOffset();
          tempEnd = tempPosition->EndOffset();
          tempPosition = tempPosition->Parent();
        }
      } else {
        tempPosition = SearchForText(tempPosition, false);
        if (!tempPosition) {
          return NS_OK;
        }
        tempStart = tempEnd = -1;
      }
      continue;
    }

    AccessibleTextBoundary startBoundary, endBoundary;
    switch (aBoundary) {
      case nsIAccessiblePivot::CHAR_BOUNDARY:
        startBoundary = nsIAccessibleText::BOUNDARY_CHAR;
        endBoundary = nsIAccessibleText::BOUNDARY_CHAR;
        break;
      case nsIAccessiblePivot::WORD_BOUNDARY:
        startBoundary = nsIAccessibleText::BOUNDARY_WORD_START;
        endBoundary = nsIAccessibleText::BOUNDARY_WORD_END;
        break;
      default:
        return NS_ERROR_INVALID_ARG;
    }

    nsAutoString unusedText;
    int32_t newStart = 0, newEnd = 0, currentEnd = tempEnd;
    text->TextAtOffset(tempEnd, endBoundary, &newStart, &tempEnd, unusedText);
    text->TextBeforeOffset(tempEnd, startBoundary, &newStart, &newEnd,
                           unusedText);
    int32_t potentialStart = newEnd == tempEnd ? newStart : newEnd;
    tempStart = potentialStart > tempStart ? potentialStart : currentEnd;

    // The offset range we've obtained might have embedded characters in it,
    // limit the range to the start of the first occurrence of an embedded
    // character.
    Accessible* childAtOffset = nullptr;
    for (int32_t i = tempStart; i < tempEnd; i++) {
      childAtOffset = text->GetChildAtOffset(i);
      if (childAtOffset && !childAtOffset->IsText()) {
        tempEnd = i;
        break;
      }
    }
    // If there's an embedded character at the very start of the range, we
    // instead want to traverse into it. So restart the movement with
    // the child as the starting point.
    if (childAtOffset && !childAtOffset->IsText() &&
        tempStart == static_cast<int32_t>(childAtOffset->StartOffset())) {
      tempPosition = childAtOffset;
      tempStart = tempEnd = -1;
      continue;
    }

    *aResult = true;

    nsCOMPtr<nsIAccessible> startPosition = mPosition;
    int32_t oldStart = mStartOffset, oldEnd = mEndOffset;
    mPosition = ToXPC(tempPosition);
    mStartOffset = tempStart;
    mEndOffset = tempEnd;
    NotifyOfPivotChange(
        startPosition ? GenericFromXPC(startPosition) : nullptr, oldStart,
        oldEnd, nsIAccessiblePivot::REASON_TEXT,
        (aArgc > 0) ? aIsFromUserInput : true);
    return NS_OK;
  }
}

NS_IMETHODIMP
xpcAccessiblePivot::MovePreviousByText(TextBoundaryType aBoundary,
                                       bool aIsFromUserInput, uint8_t aArgc,
                                       bool* aResult) {
  NS_ENSURE_ARG(aResult);

  *aResult = false;

  int32_t tempStart = mStartOffset, tempEnd = mEndOffset;
  Accessible* tempPosition = Position();
  Accessible* root = GetActiveRoot();
  if (!tempPosition) {
    return NS_OK;
  }
  while (true) {
    Accessible* curPosition = tempPosition;
    HyperTextAccessibleBase* text = nullptr;
    // Find the nearest text node using a reverse preorder traversal starting
    // from the current node.
    if (!(text = tempPosition->AsHyperTextBase())) {
      Accessible* found = SearchForText(tempPosition, true);
      if (!found) {
        return NS_OK;
      }
      if (found != curPosition) {
        tempStart = tempEnd = -1;
      }
      tempPosition = found;
      text = found->AsHyperTextBase();
    }

    // If the search led to the parent of the node we started on (e.g. when
    // starting on a text leaf), start the text movement from the end of that
    // node, otherwise we just default to 0.
    if (tempStart == -1) {
      if (tempPosition != curPosition) {
        tempStart = tempPosition == curPosition->Parent()
                        ? text->GetChildOffset(curPosition)
                        : static_cast<int32_t>(text->CharacterCount());
      } else {
        tempStart = 0;
      }
    }

    // If there's no more text on the current node, try to find the previous
    // text node; if there isn't one, bail out.
    if (tempStart == 0) {
      if (tempPosition == root) {
        return NS_OK;
      }

      // If we're currently sitting on a link, try move to either the previous
      // sibling or the parent, whichever is closer to the current end
      // offset. Otherwise, do a forward search for the next node to land on
      // (we don't do this in the first case because we don't want to go to
      // the subtree).
      Accessible* sibling = tempPosition->PrevSibling();
      if (tempPosition->IsLink()) {
        if (sibling && sibling->IsLink()) {
          HyperTextAccessibleBase* siblingText = sibling->AsHyperTextBase();
          tempStart = tempEnd =
              siblingText ? static_cast<int32_t>(siblingText->CharacterCount())
                          : -1;
          tempPosition = sibling;
        } else {
          tempStart = tempPosition->StartOffset();
          tempEnd = tempPosition->EndOffset();
          tempPosition = tempPosition->Parent();
        }
      } else {
        Accessible* tempText = SearchForText(tempPosition, true);
        if (!tempText) {
          return NS_OK;
        }
        tempPosition = tempText;
        tempStart = tempEnd =
            static_cast<int32_t>(tempText->AsHyperTextBase()->CharacterCount());
      }
      continue;
    }

    AccessibleTextBoundary startBoundary, endBoundary;
    switch (aBoundary) {
      case nsIAccessiblePivot::CHAR_BOUNDARY:
        startBoundary = nsIAccessibleText::BOUNDARY_CHAR;
        endBoundary = nsIAccessibleText::BOUNDARY_CHAR;
        break;
      case nsIAccessiblePivot::WORD_BOUNDARY:
        startBoundary = nsIAccessibleText::BOUNDARY_WORD_START;
        endBoundary = nsIAccessibleText::BOUNDARY_WORD_END;
        break;
      default:
        return NS_ERROR_INVALID_ARG;
    }

    nsAutoString unusedText;
    int32_t newStart = 0, newEnd = 0, currentStart = tempStart,
            potentialEnd = 0;
    text->TextBeforeOffset(tempStart, startBoundary, &newStart, &newEnd,
                           unusedText);
    if (newStart < tempStart) {
      tempStart = newEnd >= currentStart ? newStart : newEnd;
    } else {
      // XXX: In certain odd cases newStart is equal to tempStart
      text->TextBeforeOffset(tempStart - 1, startBoundary, &newStart,
                             &tempStart, unusedText);
    }
    text->TextAtOffset(tempStart, endBoundary, &newStart, &potentialEnd,
                       unusedText);
    tempEnd = potentialEnd < tempEnd ? potentialEnd : currentStart;

    // The offset range we've obtained might have embedded characters in it,
    // limit the range to the start of the last occurrence of an embedded
    // character.
    Accessible* childAtOffset = nullptr;
    for (int32_t i = tempEnd - 1; i >= tempStart; i--) {
      childAtOffset = text->GetChildAtOffset(i);
      if (childAtOffset && !childAtOffset->IsText()) {
        tempStart = childAtOffset->EndOffset();
        break;
      }
    }
    // If there's an embedded character at the very end of the range, we
    // instead want to traverse into it. So restart the movement with
    // the child as the starting point.
    if (childAtOffset && !childAtOffset->IsText() &&
        tempEnd == static_cast<int32_t>(childAtOffset->EndOffset())) {
      HyperTextAccessibleBase* childText = childAtOffset->AsHyperTextBase();
      tempPosition = childAtOffset;
      tempStart = tempEnd =
          childText ? static_cast<int32_t>(childText->CharacterCount()) : -1;
      continue;
    }

    *aResult = true;

    nsCOMPtr<nsIAccessible> startPosition = mPosition;
    int32_t oldStart = mStartOffset, oldEnd = mEndOffset;
    mPosition = ToXPC(tempPosition);
    mStartOffset = tempStart;
    mEndOffset = tempEnd;

    NotifyOfPivotChange(
        startPosition ? GenericFromXPC(startPosition) : nullptr, oldStart,
        oldEnd, nsIAccessiblePivot::REASON_TEXT,
        (aArgc > 0) ? aIsFromUserInput : true);
    return NS_OK;
  }
}

NS_IMETHODIMP
xpcAccessiblePivot::MoveToPoint(nsIAccessibleTraversalRule* aRule, int32_t aX,
                                int32_t aY, bool aIgnoreNoMatch,
                                bool aIsFromUserInput, uint8_t aArgc,
                                bool* aResult) {
  NS_ENSURE_ARG_POINTER(aResult);
  NS_ENSURE_ARG_POINTER(aRule);

  *aResult = false;

  Accessible* root = GetActiveRoot();
  NS_ENSURE_TRUE(root && !IsDefunct52(root), NS_ERROR_NOT_IN_TREE);

  RuleCache52 cache(aRule);
  Accessible* match = nullptr;
  Accessible* child =
      root->ChildAtPoint(aX, aY, Accessible::EWhichChildAtPoint::DeepestChild);
  while (child && root != child) {
    uint16_t filtered = nsIAccessibleTraversalRule::FILTER_IGNORE;
    nsresult rv = cache.ApplyFilter(child, &filtered);
    NS_ENSURE_SUCCESS(rv, rv);

    // Ignore any matching nodes that were below this one
    if (filtered & nsIAccessibleTraversalRule::FILTER_IGNORE_SUBTREE) {
      match = nullptr;
    }

    // Match if no node below this is a match
    if ((filtered & nsIAccessibleTraversalRule::FILTER_MATCH) && !match) {
      // Double-check child's bounds since the deepest child may have been out
      // of bounds. This assures we don't return a false positive.
      if (child->Bounds().Contains(aX, aY)) {
        match = child;
      }
    }

    child = child->Parent();
  }

  if (match || !aIgnoreNoMatch) {
    *aResult = MovePivotInternal(match, nsIAccessiblePivot::REASON_POINT,
                                 (aArgc > 0) ? aIsFromUserInput : true);
  }

  return NS_OK;
}

NS_IMETHODIMP
xpcAccessiblePivot::AddObserver(nsIAccessiblePivotObserver* aObserver) {
  NS_ENSURE_ARG(aObserver);

  mObservers.AppendElement(aObserver);

  return NS_OK;
}

NS_IMETHODIMP
xpcAccessiblePivot::RemoveObserver(nsIAccessiblePivotObserver* aObserver) {
  NS_ENSURE_ARG(aObserver);

  return mObservers.RemoveElement(aObserver) ? NS_OK : NS_ERROR_FAILURE;
}

Accessible* xpcAccessiblePivot::GetActiveRoot() {
  if (mModalRoot) {
    if (Accessible* modalRoot = GenericFromXPC(mModalRoot)) {
      return modalRoot;
    }
  }
  return Root();
}

bool xpcAccessiblePivot::IsDescendantOf(Accessible* aAccessible,
                                        Accessible* aAncestor) {
  if (!aAncestor || IsDefunct52(aAncestor)) {
    return false;
  }

  Accessible* accessible = aAccessible;
  do {
    if (accessible == aAncestor) {
      return true;
    }
  } while ((accessible = accessible->Parent()));

  return false;
}

bool xpcAccessiblePivot::MovePivotInternal(Accessible* aPosition,
                                           PivotMoveReason aReason,
                                           bool aIsFromUserInput) {
  nsCOMPtr<nsIAccessible> oldPosition = mPosition.forget();
  mPosition = ToXPC(aPosition);
  int32_t oldStart = mStartOffset, oldEnd = mEndOffset;
  mStartOffset = mEndOffset = -1;

  return NotifyOfPivotChange(
      oldPosition ? GenericFromXPC(oldPosition) : nullptr, oldStart, oldEnd,
      aReason, aIsFromUserInput);
}

Accessible* xpcAccessiblePivot::AdjustStartPosition(Accessible* aAccessible,
                                                    RuleCache52& aCache,
                                                    uint16_t* aFilterResult,
                                                    nsresult* aResult) {
  Accessible* matched = aAccessible;
  *aResult = aCache.ApplyFilter(aAccessible, aFilterResult);

  Accessible* root = Root();
  Accessible* modalRoot = mModalRoot ? GenericFromXPC(mModalRoot) : nullptr;
  if (aAccessible != root && aAccessible != modalRoot) {
    for (Accessible* temp = aAccessible->Parent();
         temp && temp != root && temp != modalRoot; temp = temp->Parent()) {
      uint16_t filtered = nsIAccessibleTraversalRule::FILTER_IGNORE;
      *aResult = aCache.ApplyFilter(temp, &filtered);
      NS_ENSURE_SUCCESS(*aResult, nullptr);
      if (filtered & nsIAccessibleTraversalRule::FILTER_IGNORE_SUBTREE) {
        *aFilterResult = filtered;
        matched = temp;
      }
    }
  }

  if (aAccessible == Position() && mStartOffset != -1 && mEndOffset != -1) {
    if (HyperTextAccessibleBase* text = aAccessible->AsHyperTextBase()) {
      matched = text->GetChildAtOffset(mStartOffset);
    }
  }

  return matched;
}

Accessible* xpcAccessiblePivot::SearchBackward(
    Accessible* aAccessible, nsIAccessibleTraversalRule* aRule,
    bool aSearchCurrent, nsresult* aResult) {
  *aResult = NS_OK;

  // Initial position could be unset, in that case return null.
  if (!aAccessible) {
    return nullptr;
  }

  RuleCache52 cache(aRule);
  uint16_t filtered = nsIAccessibleTraversalRule::FILTER_IGNORE;
  Accessible* accessible =
      AdjustStartPosition(aAccessible, cache, &filtered, aResult);
  NS_ENSURE_SUCCESS(*aResult, nullptr);
  if (!accessible) {
    return nullptr;
  }

  if (aSearchCurrent &&
      (filtered & nsIAccessibleTraversalRule::FILTER_MATCH)) {
    return accessible;
  }

  Accessible* root = GetActiveRoot();
  while (accessible != root) {
    Accessible* parent = accessible->Parent();
    int32_t idxInParent = accessible->IndexInParent();
    while (idxInParent > 0) {
      if (!(accessible = parent->ChildAt(--idxInParent))) {
        continue;
      }

      *aResult = cache.ApplyFilter(accessible, &filtered);
      NS_ENSURE_SUCCESS(*aResult, nullptr);

      Accessible* lastChild = nullptr;
      while (
          !(filtered & nsIAccessibleTraversalRule::FILTER_IGNORE_SUBTREE) &&
          (lastChild = accessible->LastChild())) {
        parent = accessible;
        accessible = lastChild;
        idxInParent = accessible->IndexInParent();
        *aResult = cache.ApplyFilter(accessible, &filtered);
        NS_ENSURE_SUCCESS(*aResult, nullptr);
      }

      if (filtered & nsIAccessibleTraversalRule::FILTER_MATCH) {
        return accessible;
      }
    }

    if (!(accessible = parent)) {
      break;
    }

    *aResult = cache.ApplyFilter(accessible, &filtered);
    NS_ENSURE_SUCCESS(*aResult, nullptr);

    if (filtered & nsIAccessibleTraversalRule::FILTER_MATCH) {
      return accessible;
    }
  }

  return nullptr;
}

Accessible* xpcAccessiblePivot::SearchForward(
    Accessible* aAccessible, nsIAccessibleTraversalRule* aRule,
    bool aSearchCurrent, nsresult* aResult) {
  *aResult = NS_OK;

  // Initial position could be not set, in that case begin search from root.
  Accessible* root = GetActiveRoot();
  Accessible* accessible = (!aAccessible) ? root : aAccessible;
  if (!accessible) {
    return nullptr;
  }

  RuleCache52 cache(aRule);

  uint16_t filtered = nsIAccessibleTraversalRule::FILTER_IGNORE;
  accessible = AdjustStartPosition(accessible, cache, &filtered, aResult);
  NS_ENSURE_SUCCESS(*aResult, nullptr);
  if (!accessible) {
    return nullptr;
  }
  if (aSearchCurrent &&
      (filtered & nsIAccessibleTraversalRule::FILTER_MATCH)) {
    return accessible;
  }

  while (true) {
    Accessible* firstChild = nullptr;
    while (!(filtered & nsIAccessibleTraversalRule::FILTER_IGNORE_SUBTREE) &&
           (firstChild = accessible->FirstChild())) {
      accessible = firstChild;
      *aResult = cache.ApplyFilter(accessible, &filtered);
      NS_ENSURE_SUCCESS(*aResult, nullptr);

      if (filtered & nsIAccessibleTraversalRule::FILTER_MATCH) {
        return accessible;
      }
    }

    Accessible* sibling = nullptr;
    Accessible* temp = accessible;
    do {
      if (temp == root) {
        break;
      }

      sibling = temp->NextSibling();

      if (sibling) {
        break;
      }
    } while ((temp = temp->Parent()));

    if (!sibling) {
      break;
    }

    accessible = sibling;
    *aResult = cache.ApplyFilter(accessible, &filtered);
    NS_ENSURE_SUCCESS(*aResult, nullptr);

    if (filtered & nsIAccessibleTraversalRule::FILTER_MATCH) {
      return accessible;
    }
  }

  return nullptr;
}

Accessible* xpcAccessiblePivot::SearchForText(Accessible* aAccessible,
                                              bool aBackward) {
  Accessible* root = GetActiveRoot();
  Accessible* accessible = aAccessible;
  while (true) {
    Accessible* child = nullptr;

    while ((child = (aBackward ? accessible->LastChild()
                               : accessible->FirstChild()))) {
      accessible = child;
      if (child->IsHyperText()) {
        return child;
      }
    }

    Accessible* sibling = nullptr;
    Accessible* temp = accessible;
    do {
      if (temp == root) {
        break;
      }

      if (temp != aAccessible && temp->IsHyperText()) {
        return temp;
      }

      sibling = aBackward ? temp->PrevSibling() : temp->NextSibling();

      if (sibling) {
        break;
      }
    } while ((temp = temp->Parent()));

    if (!sibling) {
      break;
    }

    accessible = sibling;
    if (accessible->IsHyperText()) {
      return accessible;
    }
  }

  return nullptr;
}

bool xpcAccessiblePivot::NotifyOfPivotChange(Accessible* aOldPosition,
                                             int32_t aOldStart,
                                             int32_t aOldEnd,
                                             PivotMoveReason aReason,
                                             bool aIsFromUserInput) {
  if (aOldPosition == Position() && aOldStart == mStartOffset &&
      aOldEnd == mEndOffset) {
    return false;
  }

  nsCOMPtr<nsIAccessible> xpcOldPos = ToXPC(aOldPosition);  // death grip
  for (const nsCOMPtr<nsIAccessiblePivotObserver>& obs :
       mObservers.ForwardRange()) {
    obs->OnPivotChanged(this, xpcOldPos, aOldStart, aOldEnd, aReason,
                        aIsFromUserInput);
  }

  // 52's document fired a virtual cursor change event for every move.
  if (nsCoreUtils::AccEventObserversExist()) {
    Accessible* root = Root();
    nsCOMPtr<nsIAccessibleDocument> doc = do_QueryInterface(mRoot);
    nsINode* node =
        root && root->IsLocal() ? root->AsLocal()->GetNode() : nullptr;
    RefPtr<nsIAccessibleEvent> event = new xpcAccVirtualCursorChangeEvent(
        kEventVirtualCursorChanged153, mRoot, doc, node, aIsFromUserInput,
        xpcOldPos, aOldStart, aOldEnd, aReason);
    nsCoreUtils::DispatchAccEvent(std::move(event));
  }

  return true;
}

nsresult RuleCache52::ApplyFilter(Accessible* aAccessible, uint16_t* aResult) {
  *aResult = nsIAccessibleTraversalRule::FILTER_IGNORE;

  if (!mAcceptRoles) {
    nsresult rv = mRule->GetMatchRoles(&mAcceptRoles, &mAcceptRolesLength);
    NS_ENSURE_SUCCESS(rv, rv);
    rv = mRule->GetPreFilter(&mPreFilter);
    NS_ENSURE_SUCCESS(rv, rv);
  }

  if (mPreFilter) {
    uint64_t state = aAccessible->State();

    if ((nsIAccessibleTraversalRule::PREFILTER_INVISIBLE & mPreFilter) &&
        (state & states::INVISIBLE)) {
      return NS_OK;
    }

    if ((nsIAccessibleTraversalRule::PREFILTER_OFFSCREEN & mPreFilter) &&
        (state & states::OFFSCREEN)) {
      return NS_OK;
    }

    if ((nsIAccessibleTraversalRule::PREFILTER_NOT_FOCUSABLE & mPreFilter) &&
        !(state & states::FOCUSABLE)) {
      return NS_OK;
    }

    LocalAccessible* local = aAccessible->AsLocal();
    if (nsIAccessibleTraversalRule::PREFILTER_ARIA_HIDDEN & mPreFilter) {
      nsIContent* content = local ? local->GetContent() : nullptr;
      if (content && aria::IsValidARIAHidden(content)) {
        *aResult |= nsIAccessibleTraversalRule::FILTER_IGNORE_SUBTREE;
        return NS_OK;
      }
    }

    if ((nsIAccessibleTraversalRule::PREFILTER_TRANSPARENT & mPreFilter) &&
        !(state & states::OPAQUE1)) {
      nsIFrame* frame = local ? local->GetFrame() : nullptr;
      if (frame && frame->StyleEffects()->mOpacity == 0.0f) {
        *aResult |= nsIAccessibleTraversalRule::FILTER_IGNORE_SUBTREE;
        return NS_OK;
      }
    }
  }

  if (mAcceptRolesLength > 0) {
    uint32_t accessibleRole = ToRole52(aAccessible->Role());
    bool matchesRole = false;
    for (uint32_t idx = 0; idx < mAcceptRolesLength; idx++) {
      matchesRole = mAcceptRoles[idx] == accessibleRole;
      if (matchesRole) {
        break;
      }
    }
    if (!matchesRole) {
      return NS_OK;
    }
  }

  return mRule->Match(ToXPC(aAccessible), aResult);
}

////////////////////////////////////////////////////////////////////////////////
// nsIAccessiblePivot153

NS_IMETHODIMP
xpcAccessiblePivot::Next(nsIAccessible* aAnchor,
                         nsIAccessibleTraversalRule* aRule, bool aIncludeStart,
                         uint8_t aArgc, nsIAccessible** aResult) {
  NS_ENSURE_ARG(aResult);
  NS_ENSURE_ARG(aRule);

  Accessible* root = Root();
  Accessible* anchor = GenericFromXPC(aAnchor);
  NS_ENSURE_TRUE(root && anchor, NS_ERROR_NOT_IN_TREE);

  Pivot pivot(Root());
  xpcPivotRule rule(aRule);
  Accessible* result =
      pivot.Next(anchor, rule, (aArgc > 0) ? aIncludeStart : false);
  NS_IF_ADDREF(*aResult = ToXPC(result));

  return NS_OK;
}

NS_IMETHODIMP
xpcAccessiblePivot::Prev(nsIAccessible* aAnchor,
                         nsIAccessibleTraversalRule* aRule, bool aIncludeStart,
                         uint8_t aArgc, nsIAccessible** aResult) {
  NS_ENSURE_ARG(aResult);
  NS_ENSURE_ARG(aRule);

  Accessible* root = Root();
  Accessible* anchor = GenericFromXPC(aAnchor);
  NS_ENSURE_TRUE(root && anchor, NS_ERROR_NOT_IN_TREE);

  Pivot pivot(Root());
  xpcPivotRule rule(aRule);
  Accessible* result =
      pivot.Prev(anchor, rule, (aArgc > 0) ? aIncludeStart : false);
  NS_IF_ADDREF(*aResult = ToXPC(result));

  return NS_OK;
}

NS_IMETHODIMP
xpcAccessiblePivot::First(nsIAccessibleTraversalRule* aRule,
                          nsIAccessible** aResult) {
  NS_ENSURE_ARG(aResult);
  NS_ENSURE_ARG(aRule);

  Accessible* root = Root();
  NS_ENSURE_TRUE(root, NS_ERROR_NOT_IN_TREE);

  Pivot pivot(root);
  xpcPivotRule rule(aRule);
  Accessible* result = pivot.First(rule);
  NS_IF_ADDREF(*aResult = ToXPC(result));

  return NS_OK;
}

NS_IMETHODIMP
xpcAccessiblePivot::Last(nsIAccessibleTraversalRule* aRule,
                         nsIAccessible** aResult) {
  NS_ENSURE_ARG(aResult);
  NS_ENSURE_ARG(aRule);

  Accessible* root = Root();
  NS_ENSURE_TRUE(root, NS_ERROR_NOT_IN_TREE);

  Pivot pivot(root);
  xpcPivotRule rule(aRule);
  Accessible* result = pivot.Last(rule);
  NS_IF_ADDREF(*aResult = ToXPC(result));

  return NS_OK;
}

NS_IMETHODIMP
xpcAccessiblePivot::AtPoint(int32_t aX, int32_t aY,
                            nsIAccessibleTraversalRule* aRule,
                            nsIAccessible** aResult) {
  NS_ENSURE_ARG_POINTER(aResult);
  NS_ENSURE_ARG_POINTER(aRule);

  Accessible* root = Root();
  NS_ENSURE_TRUE(root, NS_ERROR_NOT_IN_TREE);

  xpcPivotRule rule(aRule);
  Pivot pivot(root);

  Accessible* result = pivot.AtPoint(aX, aY, rule);
  NS_IF_ADDREF(*aResult = ToXPC(result));

  return NS_OK;
}

uint16_t xpcPivotRule::Match(Accessible* aAcc) {
  uint16_t matchResult = nsIAccessibleTraversalRule::FILTER_IGNORE;

  DebugOnly<nsresult> rv = mRule->Match(ToXPC(aAcc), &matchResult);
  MOZ_ASSERT(NS_SUCCEEDED(rv));

  return matchResult;
}
