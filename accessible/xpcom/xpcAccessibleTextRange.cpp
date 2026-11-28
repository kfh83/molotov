/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "xpcAccessibleTextRange.h"

#include "TextRange-inl.h"

#include "nsComponentManagerUtils.h"
#include "nsIMutableArray.h"
#include "nsQueryObject.h"
#include "xpcAccessibleDocument.h"
#include "mozilla/a11y/HyperTextAccessibleBase.h"

using namespace mozilla;
using namespace mozilla::a11y;

// nsISupports and cycle collection

NS_INTERFACE_MAP_BEGIN(xpcAccessibleTextRange)
  NS_INTERFACE_MAP_ENTRY(nsIAccessibleTextRange)
  NS_INTERFACE_MAP_ENTRY(nsIAccessibleTextRange153)
  NS_INTERFACE_MAP_ENTRY_CONCRETE(xpcAccessibleTextRange)
  NS_INTERFACE_MAP_ENTRY_AMBIGUOUS(nsISupports, nsIAccessibleTextRange)
NS_INTERFACE_MAP_END

NS_IMPL_ADDREF(xpcAccessibleTextRange)
NS_IMPL_RELEASE(xpcAccessibleTextRange)

a11y::TextRange xpcAccessibleTextRange::Range() {
  return a11y::TextRange(mRoot->ToInternalGeneric(),
                         mStartContainer->ToInternalGeneric(), mStartOffset,
                         mEndContainer->ToInternalGeneric(), mEndOffset);
}

void xpcAccessibleTextRange::SetRange(TextRange& aRange) {
  mRoot = ToXPCText(aRange.Root());
  mStartContainer = ToXPCText(aRange.StartContainer());
  mStartOffset = aRange.StartOffset();
  mEndContainer = ToXPCText(aRange.EndContainer());
  mEndOffset = aRange.EndOffset();
}

// nsIAccessibleTextRange

NS_IMETHODIMP
xpcAccessibleTextRange::GetStartContainer(nsIAccessibleText** aAnchor) {
  NS_ENSURE_ARG_POINTER(aAnchor);
  NS_IF_ADDREF(*aAnchor = mStartContainer);
  return NS_OK;
}

NS_IMETHODIMP
xpcAccessibleTextRange::GetStartOffset(int32_t* aOffset) {
  NS_ENSURE_ARG_POINTER(aOffset);
  *aOffset = mStartOffset;
  return NS_OK;
}

NS_IMETHODIMP
xpcAccessibleTextRange::GetEndContainer(nsIAccessibleText** aAnchor) {
  NS_ENSURE_ARG_POINTER(aAnchor);
  NS_IF_ADDREF(*aAnchor = mEndContainer);
  return NS_OK;
}

NS_IMETHODIMP
xpcAccessibleTextRange::GetEndOffset(int32_t* aOffset) {
  NS_ENSURE_ARG_POINTER(aOffset);
  *aOffset = mEndOffset;
  return NS_OK;
}

NS_IMETHODIMP
xpcAccessibleTextRange::GetContainer(nsIAccessible** aContainer) {
  NS_ENSURE_ARG_POINTER(aContainer);
  NS_IF_ADDREF(*aContainer = ToXPC(Range().Container()));
  return NS_OK;
}

NS_IMETHODIMP
xpcAccessibleTextRange::Compare(nsIAccessibleTextRange* aOtherRange,
                                bool* aResult) {
  RefPtr<xpcAccessibleTextRange> xpcRange(do_QueryObject(aOtherRange));
  if (!xpcRange || !aResult) return NS_ERROR_INVALID_ARG;

  *aResult = (Range() == xpcRange->Range());
  return NS_OK;
}

NS_IMETHODIMP
xpcAccessibleTextRange::CompareEndPoints(uint32_t aEndPoint,
                                         nsIAccessibleTextRange* aOtherRange,
                                         uint32_t aOtherRangeEndPoint,
                                         int32_t* aResult) {
  RefPtr<xpcAccessibleTextRange> xpcRange(do_QueryObject(aOtherRange));
  if (!xpcRange || !aResult) return NS_ERROR_INVALID_ARG;

  TextRange thisRange = Range();
  TextRange otherRange = xpcRange->Range();
  TextPoint p = (aEndPoint == nsIAccessibleTextRange::EndPoint_Start)
                    ? thisRange.StartPoint()
                    : thisRange.EndPoint();
  TextPoint otherPoint =
      (aOtherRangeEndPoint == nsIAccessibleTextRange::EndPoint_Start)
                             ? otherRange.StartPoint()
                             : otherRange.EndPoint();

  if (p == otherPoint) {
    *aResult = 0;
  } else {
    *aResult = p < otherPoint ? -1 : 1;
  }

  return NS_OK;
}

NS_IMETHODIMP
xpcAccessibleTextRange::Crop(nsIAccessible* aContainer, bool* aSuccess) {
  Accessible* container = GenericFromXPC(aContainer);
  NS_ENSURE_TRUE(container, NS_ERROR_INVALID_ARG);

  TextRange range = Range();
  *aSuccess = range.Crop(container);
  if (*aSuccess) {
    SetRange(range);
  }
  return NS_OK;
}

// nsIAccessibleTextRange (52-only members)

// Returns the range's closest hypertext container (null if none) and the
// range's start and end offsets transformed into it.
static Accessible* ContainerOffsets(const a11y::TextRange& aRange,
                                    int32_t* aStart, int32_t* aEnd) {
  Accessible* container = aRange.Container();
  while (container && !container->IsHyperText()) {
    container = container->Parent();
  }
  HyperTextAccessibleBase* hyper =
      container ? container->AsHyperTextBase() : nullptr;
  if (!hyper) {
    return nullptr;
  }
  *aStart = hyper
                ->TransformOffset(aRange.StartContainer(), aRange.StartOffset(),
                                  false)
                .second;
  *aEnd =
      hyper->TransformOffset(aRange.EndContainer(), aRange.EndOffset(), true)
          .second;
  return container;
}

NS_IMETHODIMP
xpcAccessibleTextRange::GetEmbeddedChildren(nsIArray** aList) {
  NS_ENSURE_ARG_POINTER(aList);
  nsresult rv = NS_OK;
  nsCOMPtr<nsIMutableArray> xpcList =
      do_CreateInstance(NS_ARRAY_CONTRACTID, &rv);
  NS_ENSURE_SUCCESS(rv, rv);

  // 52 walked the paths from both end points to the common container; here
  // the embedded objects are the non-text children of the common container
  // that the range touches.
  TextRange range = Range();
  int32_t start = 0, end = 0;
  if (Accessible* container = ContainerOffsets(range, &start, &end)) {
    HyperTextAccessibleBase* hyper = container->AsHyperTextBase();
    int32_t startIdx = hyper->GetChildIndexAtOffset(start);
    int32_t endIdx = hyper->GetChildIndexAtOffset(end);
    if (endIdx < 0) {
      endIdx = static_cast<int32_t>(container->ChildCount()) - 1;
    }
    for (int32_t idx = startIdx < 0 ? 0 : startIdx; idx <= endIdx; idx++) {
      Accessible* child = container->ChildAt(idx);
      if (child && !child->IsText()) {
        xpcList->AppendElement(static_cast<nsIAccessible*>(ToXPC(child)),
                               false);
      }
    }
  }

  xpcList.forget(aList);
  return NS_OK;
}

NS_IMETHODIMP
xpcAccessibleTextRange::GetText(nsAString& aText) {
  aText.Truncate();
  TextRange range = Range();
  int32_t start = 0, end = 0;
  Accessible* container = ContainerOffsets(range, &start, &end);
  if (container && start < end) {
    container->AsHyperTextBase()->TextSubstring(start, end, aText);
  }
  return NS_OK;
}

// The following 52 members did nothing in 52 either.

NS_IMETHODIMP
xpcAccessibleTextRange::GetBounds(nsIArray** aRectList) { return NS_OK; }

NS_IMETHODIMP
xpcAccessibleTextRange::Move(uint32_t aUnit, int32_t aCount) { return NS_OK; }

NS_IMETHODIMP
xpcAccessibleTextRange::MoveStart(uint32_t aUnit, int32_t aCount) {
  return NS_OK;
}

NS_IMETHODIMP
xpcAccessibleTextRange::MoveEnd(uint32_t aUnit, int32_t aCount) {
  return NS_OK;
}

NS_IMETHODIMP
xpcAccessibleTextRange::Normalize(uint32_t aUnit) { return NS_OK; }

NS_IMETHODIMP
xpcAccessibleTextRange::FindText(const nsAString& aText, bool aIsBackward,
                                 bool aIsIgnoreCase,
                                 nsIAccessibleTextRange** aRange) {
  return NS_OK;
}

NS_IMETHODIMP
xpcAccessibleTextRange::FindAttr(uint32_t aAttr, nsIVariant* aVal,
                                 bool aIsBackward,
                                 nsIAccessibleTextRange** aRange) {
  return NS_OK;
}

NS_IMETHODIMP
xpcAccessibleTextRange::AddToSelection() { return NS_OK; }

NS_IMETHODIMP
xpcAccessibleTextRange::RemoveFromSelection() { return NS_OK; }

NS_IMETHODIMP
xpcAccessibleTextRange::Select() { return NS_OK; }

NS_IMETHODIMP
xpcAccessibleTextRange::ScrollIntoView(uint32_t aHow) { return NS_OK; }
