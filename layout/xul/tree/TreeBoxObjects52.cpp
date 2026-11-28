/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "TreeViewAdapters.h"

#include <algorithm>

#include "mozilla/dom/Element.h"
#include "mozilla/dom/XULTreeElement.h"
#include "nsAtomService.h"
#include "nsIDOMElement.h"
#include "nsIScriptableRegion.h"
#include "nsITreeBoxObject.h"
#include "nsITreeColumns.h"
#include "nsITreeContentView.h"
#include "nsTreeBodyFrame.h"
#include "nsTreeColumns.h"
#include "nsTreeContentView.h"
#include "nsTreeUtils.h"

using mozilla::ErrorResult;
using mozilla::dom::CallerType;
using mozilla::dom::Element;
using mozilla::dom::XULTreeElement;

static nsresult Element52(Element* aElement, nsIDOMElement** aResult) {
  nsCOMPtr<nsIDOMElement> element =
      do_QueryInterface(static_cast<nsINode*>(aElement));
  element.forget(aResult);
  return NS_OK;
}

static nsresult Column52(nsTreeColumn* aColumn, nsITreeColumn** aResult) {
  nsCOMPtr<nsITreeColumn> column = do_QueryInterface(aColumn);
  column.forget(aResult);
  return NS_OK;
}

namespace {

class TreeColumn52 final : public nsITreeColumn {
 public:
  NS_DECL_ISUPPORTS
  NS_DECL_NSITREECOLUMN

  explicit TreeColumn52(nsTreeColumn* aColumn) : mColumn(aColumn) {}

 private:
  ~TreeColumn52() = default;

  RefPtr<nsTreeColumn> mColumn;
};

NS_IMPL_ADDREF(TreeColumn52)
NS_IMPL_RELEASE(TreeColumn52)
NS_INTERFACE_MAP_BEGIN(TreeColumn52)
  NS_INTERFACE_MAP_ENTRY(nsITreeColumn)
NS_INTERFACE_MAP_END_AGGREGATED(mColumn)

NS_IMETHODIMP TreeColumn52::GetElement(nsIDOMElement** aElement) {
  return Element52(mColumn->Element(), aElement);
}

NS_IMETHODIMP TreeColumn52::GetColumns(nsITreeColumns** aColumns) {
  nsCOMPtr<nsITreeColumns> columns = do_QueryInterface(mColumn->GetColumns());
  columns.forget(aColumns);
  return NS_OK;
}

NS_IMETHODIMP TreeColumn52::GetX(int32_t* aX) {
  ErrorResult rv;
  *aX = mColumn->GetX(rv);
  return rv.StealNSResult();
}

NS_IMETHODIMP TreeColumn52::GetWidth(int32_t* aWidth) {
  ErrorResult rv;
  *aWidth = mColumn->GetWidth(rv);
  return rv.StealNSResult();
}

NS_IMETHODIMP TreeColumn52::GetId(nsAString& aId) {
  aId = mColumn->GetId();
  return NS_OK;
}

NS_IMETHODIMP TreeColumn52::GetIdConst(const char16_t** aIdConst) {
  *aIdConst = mColumn->GetId().BeginReading();
  return NS_OK;
}

NS_IMETHODIMP TreeColumn52::GetAtom(nsIAtom** aAtom) {
  *aAtom = NS_GetAtomAdapter(mColumn->GetAtom()).take();
  return NS_OK;
}

NS_IMETHODIMP TreeColumn52::GetIndex(int32_t* aIndex) {
  *aIndex = mColumn->Index();
  return NS_OK;
}

NS_IMETHODIMP TreeColumn52::GetPrimary(bool* aPrimary) {
  *aPrimary = mColumn->Primary();
  return NS_OK;
}

NS_IMETHODIMP TreeColumn52::GetCycler(bool* aCycler) {
  *aCycler = mColumn->Cycler();
  return NS_OK;
}

NS_IMETHODIMP TreeColumn52::GetEditable(bool* aEditable) {
  *aEditable = mColumn->Editable();
  return NS_OK;
}

NS_IMETHODIMP TreeColumn52::GetSelectable(bool* aSelectable) {
  nsAutoString selectable;
  mColumn->Element()->GetAttribute(u"selectable"_ns, selectable);
  *aSelectable = !selectable.EqualsLiteral("false");
  return NS_OK;
}

NS_IMETHODIMP TreeColumn52::GetType(int16_t* aType) {
  *aType = mColumn->Type();
  return NS_OK;
}

NS_IMETHODIMP TreeColumn52::GetNext(nsITreeColumn** aResult) {
  return Column52(mColumn->GetNext(), aResult);
}

NS_IMETHODIMP TreeColumn52::GetPrevious(nsITreeColumn** aResult) {
  return Column52(mColumn->GetPrevious(), aResult);
}

NS_IMETHODIMP TreeColumn52::Invalidate() {
  ErrorResult rv;
  mColumn->Invalidate(rv);
  return rv.StealNSResult();
}

class TreeColumns52 final : public nsITreeColumns {
 public:
  NS_DECL_ISUPPORTS
  NS_DECL_NSITREECOLUMNS

  explicit TreeColumns52(nsTreeColumns* aColumns) : mColumns(aColumns) {}

 private:
  ~TreeColumns52() = default;

  RefPtr<nsTreeColumns> mColumns;
};

NS_IMPL_ADDREF(TreeColumns52)
NS_IMPL_RELEASE(TreeColumns52)
NS_INTERFACE_MAP_BEGIN(TreeColumns52)
  NS_INTERFACE_MAP_ENTRY(nsITreeColumns)
NS_INTERFACE_MAP_END_AGGREGATED(mColumns)

NS_IMETHODIMP TreeColumns52::GetTree(nsITreeBoxObject** aTree) {
  nsCOMPtr<nsITreeBoxObject> tree =
      do_QueryInterface(static_cast<nsINode*>(mColumns->GetTree()));
  tree.forget(aTree);
  return NS_OK;
}

NS_IMETHODIMP TreeColumns52::GetCount(int32_t* aCount) {
  *aCount = int32_t(mColumns->Count());
  return NS_OK;
}

NS_IMETHODIMP TreeColumns52::GetLength(int32_t* aLength) {
  *aLength = int32_t(mColumns->Length());
  return NS_OK;
}

NS_IMETHODIMP TreeColumns52::GetFirstColumn(nsITreeColumn** aResult) {
  return Column52(mColumns->GetFirstColumn(), aResult);
}

NS_IMETHODIMP TreeColumns52::GetLastColumn(nsITreeColumn** aResult) {
  return Column52(mColumns->GetLastColumn(), aResult);
}

NS_IMETHODIMP TreeColumns52::GetPrimaryColumn(nsITreeColumn** aResult) {
  return Column52(mColumns->GetPrimaryColumn(), aResult);
}

NS_IMETHODIMP TreeColumns52::GetSortedColumn(nsITreeColumn** aResult) {
  return Column52(mColumns->GetSortedColumn(), aResult);
}

NS_IMETHODIMP TreeColumns52::GetKeyColumn(nsITreeColumn** aResult) {
  return Column52(mColumns->GetKeyColumn(), aResult);
}

NS_IMETHODIMP TreeColumns52::GetColumnFor(nsIDOMElement* aElement,
                                          nsITreeColumn** aResult) {
  nsCOMPtr<Element> element = do_QueryInterface(aElement);
  return Column52(mColumns->GetColumnFor(element), aResult);
}

NS_IMETHODIMP TreeColumns52::GetNamedColumn(const nsAString& aId,
                                            nsITreeColumn** aResult) {
  return Column52(mColumns->GetNamedColumn(aId), aResult);
}

NS_IMETHODIMP TreeColumns52::GetColumnAt(int32_t aIndex,
                                         nsITreeColumn** aResult) {
  return Column52(mColumns->GetColumnAt(uint32_t(aIndex)), aResult);
}

NS_IMETHODIMP TreeColumns52::InvalidateColumns() {
  mColumns->InvalidateColumns();
  return NS_OK;
}

NS_IMETHODIMP TreeColumns52::RestoreNaturalOrder() {
  RefPtr<XULTreeElement> tree = mColumns->GetTree();
  if (!tree) {
    return NS_OK;
  }
  nsCOMPtr<nsIContent> colsContent =
      nsTreeUtils::GetImmediateChild(tree, nsGkAtoms::treecols);
  if (!colsContent) {
    return NS_OK;
  }
  uint32_t i = 0;
  for (nsCOMPtr<nsIContent> child = colsContent->GetFirstChild(); child;
       child = child->GetNextSibling(), ++i) {
    if (!child->IsElement()) {
      continue;
    }
    nsAutoString ordinal;
    ordinal.AppendInt(i);
    child->AsElement()->SetAttr(kNameSpaceID_None, nsGkAtoms::ordinal,
                                ordinal, true);
  }
  mColumns->InvalidateColumns();
  tree->Invalidate();
  return NS_OK;
}

class TreeBoxObject52 final : public nsITreeBoxObject {
 public:
  NS_DECL_ISUPPORTS
  NS_DECL_NSITREEBOXOBJECT

  explicit TreeBoxObject52(XULTreeElement* aTree) : mTree(aTree) {}

 private:
  ~TreeBoxObject52() = default;

  nsTreeBodyFrame* Body() { return mTree->GetTreeBodyFrame(); }

  RefPtr<XULTreeElement> mTree;
};

NS_IMPL_ADDREF(TreeBoxObject52)
NS_IMPL_RELEASE(TreeBoxObject52)
NS_INTERFACE_MAP_BEGIN(TreeBoxObject52)
  NS_INTERFACE_MAP_ENTRY(nsITreeBoxObject)
NS_INTERFACE_MAP_END_AGGREGATED(mTree)

#define NS_TREEBOX52_COLUMN(_col52, _col)                         \
  nsTreeColumn* _col = NS_TreeColumnFrom52(_col52);               \
  if (!_col) {                                                    \
    return NS_ERROR_INVALID_ARG;                                  \
  }

NS_IMETHODIMP TreeBoxObject52::GetColumns(nsITreeColumns** aColumns) {
  RefPtr<nsTreeColumns> columns = mTree->GetColumns();
  nsCOMPtr<nsITreeColumns> columns52 = do_QueryInterface(columns);
  columns52.forget(aColumns);
  return NS_OK;
}

NS_IMETHODIMP TreeBoxObject52::GetView(nsITreeView** aView) {
  *aView = mTree->GetView(CallerType::System).take();
  return NS_OK;
}

NS_IMETHODIMP TreeBoxObject52::SetView(nsITreeView* aView) {
  ErrorResult rv;
  mTree->SetView(aView, CallerType::System, rv);
  return rv.StealNSResult();
}

NS_IMETHODIMP TreeBoxObject52::GetFocused(bool* aFocused) {
  *aFocused = mTree->Focused();
  return NS_OK;
}

NS_IMETHODIMP TreeBoxObject52::SetFocused(bool aFocused) {
  mTree->SetFocused(aFocused);
  return NS_OK;
}

NS_IMETHODIMP TreeBoxObject52::GetTreeBody(nsIDOMElement** aTreeBody) {
  RefPtr<Element> body = mTree->GetTreeBody();
  return Element52(body, aTreeBody);
}

NS_IMETHODIMP TreeBoxObject52::GetRowHeight(int32_t* aRowHeight) {
  *aRowHeight = mTree->RowHeight();
  return NS_OK;
}

NS_IMETHODIMP TreeBoxObject52::GetRowWidth(int32_t* aRowWidth) {
  *aRowWidth = mTree->RowWidth();
  return NS_OK;
}

// 153's tree body has no horizontal scrolling: its position stays 0.
NS_IMETHODIMP TreeBoxObject52::GetHorizontalPosition(int32_t* aPosition) {
  *aPosition = 0;
  return NS_OK;
}

NS_IMETHODIMP TreeBoxObject52::GetSelectionRegion(
    nsIScriptableRegion** aRegion) {
  *aRegion = nullptr;
  nsTreeBodyFrame* body = Body();
  if (!body) {
    return NS_OK;
  }
  mozilla::Maybe<mozilla::CSSIntRegion> region = body->GetSelectionRegion();
  if (!region) {
    return NS_OK;
  }
  nsresult rv;
  nsCOMPtr<nsIScriptableRegion> region52 =
      do_CreateInstance("@mozilla.org/gfx/region;1", &rv);
  NS_ENSURE_SUCCESS(rv, NS_ERROR_FAILURE);
  region52->Init();
  for (auto iter = region->RectIter(); !iter.Done(); iter.Next()) {
    const mozilla::CSSIntRect& rect = iter.Get();
    region52->UnionRect(rect.x, rect.y, rect.width, rect.height);
  }
  region52.forget(aRegion);
  return NS_OK;
}

NS_IMETHODIMP TreeBoxObject52::GetFirstVisibleRow(int32_t* aResult) {
  *aResult = mTree->GetFirstVisibleRow();
  return NS_OK;
}

NS_IMETHODIMP TreeBoxObject52::GetLastVisibleRow(int32_t* aResult) {
  *aResult = mTree->GetLastVisibleRow();
  return NS_OK;
}

NS_IMETHODIMP TreeBoxObject52::GetPageLength(int32_t* aResult) {
  *aResult = mTree->GetPageLength();
  return NS_OK;
}

NS_IMETHODIMP TreeBoxObject52::EnsureRowIsVisible(int32_t aIndex) {
  mTree->EnsureRowIsVisible(aIndex);
  return NS_OK;
}

NS_IMETHODIMP TreeBoxObject52::EnsureCellIsVisible(int32_t aRow,
                                                   nsITreeColumn* aCol) {
  NS_TREEBOX52_COLUMN(aCol, col)
  ErrorResult rv;
  mTree->EnsureCellIsVisible(aRow, col, rv);
  return rv.StealNSResult();
}

NS_IMETHODIMP TreeBoxObject52::ScrollToRow(int32_t aIndex) {
  mTree->ScrollToRow(aIndex);
  return NS_OK;
}

NS_IMETHODIMP TreeBoxObject52::ScrollByLines(int32_t aNumLines) {
  mTree->ScrollByLines(aNumLines);
  return NS_OK;
}

NS_IMETHODIMP TreeBoxObject52::ScrollByPages(int32_t aNumPages) {
  mTree->ScrollByPages(aNumPages);
  return NS_OK;
}

NS_IMETHODIMP TreeBoxObject52::ScrollToCell(int32_t aRow, nsITreeColumn* aCol) {
  NS_TREEBOX52_COLUMN(aCol, col)
  mTree->ScrollToRow(aRow);
  return NS_OK;
}

NS_IMETHODIMP TreeBoxObject52::ScrollToColumn(nsITreeColumn* aCol) {
  NS_TREEBOX52_COLUMN(aCol, col)
  return NS_OK;
}

NS_IMETHODIMP TreeBoxObject52::ScrollToHorizontalPosition(int32_t aPosition) {
  return NS_OK;
}

NS_IMETHODIMP TreeBoxObject52::Invalidate() {
  mTree->Invalidate();
  return NS_OK;
}

NS_IMETHODIMP TreeBoxObject52::InvalidateColumn(nsITreeColumn* aCol) {
  NS_TREEBOX52_COLUMN(aCol, col)
  mTree->InvalidateColumn(col);
  return NS_OK;
}

NS_IMETHODIMP TreeBoxObject52::InvalidateRow(int32_t aIndex) {
  mTree->InvalidateRow(aIndex);
  return NS_OK;
}

NS_IMETHODIMP TreeBoxObject52::InvalidateCell(int32_t aRow,
                                              nsITreeColumn* aCol) {
  NS_TREEBOX52_COLUMN(aCol, col)
  mTree->InvalidateCell(aRow, col);
  return NS_OK;
}

NS_IMETHODIMP TreeBoxObject52::InvalidateRange(int32_t aStartIndex,
                                               int32_t aEndIndex) {
  mTree->InvalidateRange(aStartIndex, aEndIndex);
  return NS_OK;
}

NS_IMETHODIMP TreeBoxObject52::InvalidateColumnRange(int32_t aStartIndex,
                                                     int32_t aEndIndex,
                                                     nsITreeColumn* aCol) {
  NS_TREEBOX52_COLUMN(aCol, col)
  nsTreeBodyFrame* body = Body();
  if (!body) {
    return NS_OK;
  }
  if (aStartIndex == aEndIndex) {
    return body->InvalidateCell(aStartIndex, col);
  }
  int32_t first = body->FirstVisibleRow();
  int32_t last = body->LastVisibleRow();
  if (aStartIndex > aEndIndex || aEndIndex < first || aStartIndex > last) {
    return NS_OK;
  }
  for (int32_t row = std::max(aStartIndex, first),
               end = std::min(aEndIndex, last);
       row <= end; ++row) {
    nsresult rv = body->InvalidateCell(row, col);
    NS_ENSURE_SUCCESS(rv, rv);
  }
  return NS_OK;
}

NS_IMETHODIMP TreeBoxObject52::GetRowAt(int32_t aX, int32_t aY,
                                        int32_t* aResult) {
  *aResult = mTree->GetRowAt(aX, aY);
  return NS_OK;
}

NS_IMETHODIMP TreeBoxObject52::GetCellAt(int32_t aX, int32_t aY, int32_t* aRow,
                                         nsITreeColumn** aCol,
                                         nsAString& aChildElt) {
  *aRow = 0;
  *aCol = nullptr;
  aChildElt.Truncate();
  nsTreeBodyFrame* body = Body();
  if (!body) {
    return NS_OK;
  }
  RefPtr<nsTreeColumn> col;
  nsAutoCString childElt;
  nsresult rv = body->GetCellAt(aX, aY, aRow, getter_AddRefs(col), childElt);
  NS_ENSURE_SUCCESS(rv, rv);
  CopyASCIItoUTF16(childElt, aChildElt);
  return Column52(col, aCol);
}

NS_IMETHODIMP TreeBoxObject52::GetCoordsForCellItem(
    int32_t aRow, nsITreeColumn* aCol, const nsAString& aElement, int32_t* aX,
    int32_t* aY, int32_t* aWidth, int32_t* aHeight) {
  *aX = *aY = *aWidth = *aHeight = 0;
  nsTreeBodyFrame* body = Body();
  if (!body) {
    return NS_OK;
  }
  nsTreeColumn* col = NS_TreeColumnFrom52(aCol);
  return body->GetCoordsForCellItem(aRow, col, NS_ConvertUTF16toUTF8(aElement),
                                    aX, aY, aWidth, aHeight);
}

NS_IMETHODIMP TreeBoxObject52::IsCellCropped(int32_t aRow, nsITreeColumn* aCol,
                                             bool* aResult) {
  *aResult = false;
  nsTreeColumn* col = NS_TreeColumnFrom52(aCol);
  ErrorResult rv;
  *aResult = mTree->IsCellCropped(aRow, col, rv);
  return rv.StealNSResult();
}

NS_IMETHODIMP TreeBoxObject52::RowCountChanged(int32_t aIndex,
                                               int32_t aCount) {
  mTree->RowCountChanged(aIndex, aCount);
  return NS_OK;
}

NS_IMETHODIMP TreeBoxObject52::BeginUpdateBatch() {
  mTree->BeginUpdateBatch();
  return NS_OK;
}

NS_IMETHODIMP TreeBoxObject52::EndUpdateBatch() {
  mTree->EndUpdateBatch();
  return NS_OK;
}

NS_IMETHODIMP TreeBoxObject52::ClearStyleAndImageCaches() {
  mTree->ClearStyleAndImageCaches();
  return NS_OK;
}

class TreeContentView52 final : public nsITreeContentView {
 public:
  NS_DECL_ISUPPORTS
  NS_DECL_NSITREECONTENTVIEW

  explicit TreeContentView52(nsTreeContentView* aView) : mView(aView) {}

 private:
  ~TreeContentView52() = default;

  RefPtr<nsTreeContentView> mView;
};

NS_IMPL_ADDREF(TreeContentView52)
NS_IMPL_RELEASE(TreeContentView52)
NS_INTERFACE_MAP_BEGIN(TreeContentView52)
  NS_INTERFACE_MAP_ENTRY(nsITreeContentView)
NS_INTERFACE_MAP_END_AGGREGATED(static_cast<nsITreeView*>(mView.get()))

NS_IMETHODIMP TreeContentView52::GetItemAtIndex(int32_t aIndex,
                                                nsIDOMElement** aResult) {
  ErrorResult rv;
  RefPtr<Element> item = mView->GetItemAtIndex(aIndex, rv);
  if (rv.Failed()) {
    return rv.StealNSResult();
  }
  return Element52(item, aResult);
}

NS_IMETHODIMP TreeContentView52::GetIndexOfItem(nsIDOMElement* aItem,
                                                int32_t* aResult) {
  nsCOMPtr<Element> item = do_QueryInterface(aItem);
  *aResult = mView->GetIndexOfItem(item);
  return NS_OK;
}

}  // namespace

nsITreeColumn* NS_NewTreeColumn52(nsTreeColumn* aColumn) {
  return new TreeColumn52(aColumn);
}

nsITreeColumns* NS_NewTreeColumns52(nsTreeColumns* aColumns) {
  return new TreeColumns52(aColumns);
}

nsITreeBoxObject* NS_NewTreeBoxObject52(XULTreeElement* aTree) {
  return new TreeBoxObject52(aTree);
}

nsITreeContentView* NS_NewTreeContentView52(nsTreeContentView* aView) {
  return new TreeContentView52(aView);
}
