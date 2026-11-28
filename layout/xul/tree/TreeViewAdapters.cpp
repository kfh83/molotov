/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "TreeViewAdapters.h"

#include "mozilla/dom/DataTransfer.h"
#include "mozilla/dom/XULTreeElement.h"
#include "nsCycleCollectionParticipant.h"
#include "nsIDOMDataTransfer.h"
#include "nsITreeBoxObject.h"
#include "nsITreeColumns.h"
#include "nsITreeSelection.h"
#include "nsIXPConnect.h"
#include "nsQueryObject.h"
#include "nsTreeColumns.h"

using mozilla::dom::DataTransfer;
using mozilla::dom::XULTreeElement;

nsTreeColumn* NS_TreeColumnFrom52(nsITreeColumn* aColumn) {
  RefPtr<nsTreeColumn> column = do_QueryObject(aColumn);
  return column.get();
}

XULTreeElement* NS_TreeElementFrom52(nsITreeBoxObject* aTree) {
  nsCOMPtr<nsINode> node = do_QueryInterface(aTree);
  return XULTreeElement::FromNodeOrNull(node.get());
}

DataTransfer* NS_DataTransferFrom52(nsIDOMDataTransfer* aDataTransfer) {
  RefPtr<DataTransfer> dataTransfer = do_QueryObject(aDataTransfer);
  return dataTransfer.get();
}

static already_AddRefed<nsITreeColumn> TreeColumn52(nsTreeColumn* aColumn) {
  nsCOMPtr<nsITreeColumn> column = do_QueryInterface(aColumn);
  return column.forget();
}

namespace {

// A view that reached the engine through the 52 interface, seen through
// nsITreeView153.
#define NS_TREEVIEW52TO153_IID                       \
  {0x36c6fdb4,                                       \
   0x01dc,                                           \
   0x4b79,                                           \
   {0xbd, 0x01, 0x08, 0xbb, 0xfd, 0xa1, 0xcb, 0x31}}

class TreeView52To153 final : public nsITreeView153 {
 public:
  NS_INLINE_DECL_STATIC_IID(NS_TREEVIEW52TO153_IID)
  NS_DECL_CYCLE_COLLECTING_ISUPPORTS
  NS_DECL_CYCLE_COLLECTION_CLASS(TreeView52To153)
  NS_DECL_NSITREEVIEW153

  explicit TreeView52To153(nsITreeView* aView) : mView(aView) {}

  nsITreeView* Inner() const { return mView; }

 private:
  ~TreeView52To153() = default;

  nsCOMPtr<nsITreeView> mView;
};

NS_IMPL_CYCLE_COLLECTION(TreeView52To153, mView)
NS_IMPL_CYCLE_COLLECTING_ADDREF(TreeView52To153)
NS_IMPL_CYCLE_COLLECTING_RELEASE(TreeView52To153)
NS_INTERFACE_MAP_BEGIN_CYCLE_COLLECTION(TreeView52To153)
  NS_INTERFACE_MAP_ENTRY(nsITreeView153)
  NS_INTERFACE_MAP_ENTRY_CONCRETE(TreeView52To153)
  NS_INTERFACE_MAP_ENTRY(nsISupports)
NS_INTERFACE_MAP_END

NS_IMETHODIMP
TreeView52To153::GetRowCount(int32_t* aRowCount) {
  return mView->GetRowCount(aRowCount);
}

NS_IMETHODIMP
TreeView52To153::GetSelection(nsITreeSelection153** aSelection) {
  nsCOMPtr<nsITreeSelection> selection;
  nsresult rv = mView->GetSelection(getter_AddRefs(selection));
  NS_ENSURE_SUCCESS(rv, rv);
  nsCOMPtr<nsITreeSelection153> selection153 = do_QueryInterface(selection);
  selection153.forget(aSelection);
  return NS_OK;
}

NS_IMETHODIMP
TreeView52To153::SetSelection(nsITreeSelection153* aSelection) {
  nsCOMPtr<nsITreeSelection> selection = do_QueryInterface(aSelection);
  return mView->SetSelection(selection);
}

NS_IMETHODIMP
TreeView52To153::GetRowProperties(int32_t aIndex, nsAString& aResult) {
  return mView->GetRowProperties(aIndex, aResult);
}

NS_IMETHODIMP
TreeView52To153::GetCellProperties(int32_t aRow, nsTreeColumn* aCol,
                                   nsAString& aResult) {
  nsCOMPtr<nsITreeColumn> col = TreeColumn52(aCol);
  return mView->GetCellProperties(aRow, col, aResult);
}

NS_IMETHODIMP
TreeView52To153::GetColumnProperties(nsTreeColumn* aCol, nsAString& aResult) {
  nsCOMPtr<nsITreeColumn> col = TreeColumn52(aCol);
  return mView->GetColumnProperties(col, aResult);
}

NS_IMETHODIMP
TreeView52To153::IsContainer(int32_t aIndex, bool* aResult) {
  return mView->IsContainer(aIndex, aResult);
}

NS_IMETHODIMP
TreeView52To153::IsContainerOpen(int32_t aIndex, bool* aResult) {
  return mView->IsContainerOpen(aIndex, aResult);
}

NS_IMETHODIMP
TreeView52To153::IsContainerEmpty(int32_t aIndex, bool* aResult) {
  return mView->IsContainerEmpty(aIndex, aResult);
}

NS_IMETHODIMP
TreeView52To153::IsSeparator(int32_t aIndex, bool* aResult) {
  return mView->IsSeparator(aIndex, aResult);
}

NS_IMETHODIMP
TreeView52To153::IsSorted(bool* aResult) { return mView->IsSorted(aResult); }

NS_IMETHODIMP
TreeView52To153::CanDrop(int32_t aIndex, int32_t aOrientation,
                         DataTransfer* aDataTransfer, bool* aResult) {
  nsCOMPtr<nsIDOMDataTransfer> dataTransfer =
      do_QueryInterface(static_cast<nsISupports*>(aDataTransfer));
  return mView->CanDrop(aIndex, aOrientation, dataTransfer, aResult);
}

NS_IMETHODIMP
TreeView52To153::Drop(int32_t aRow, int32_t aOrientation,
                      DataTransfer* aDataTransfer) {
  nsCOMPtr<nsIDOMDataTransfer> dataTransfer =
      do_QueryInterface(static_cast<nsISupports*>(aDataTransfer));
  return mView->Drop(aRow, aOrientation, dataTransfer);
}

NS_IMETHODIMP
TreeView52To153::GetParentIndex(int32_t aRowIndex, int32_t* aResult) {
  return mView->GetParentIndex(aRowIndex, aResult);
}

NS_IMETHODIMP
TreeView52To153::HasNextSibling(int32_t aRowIndex, int32_t aAfterIndex,
                                bool* aResult) {
  return mView->HasNextSibling(aRowIndex, aAfterIndex, aResult);
}

NS_IMETHODIMP
TreeView52To153::GetLevel(int32_t aIndex, int32_t* aResult) {
  return mView->GetLevel(aIndex, aResult);
}

NS_IMETHODIMP
TreeView52To153::GetImageSrc(int32_t aRow, nsTreeColumn* aCol,
                             nsAString& aResult) {
  nsCOMPtr<nsITreeColumn> col = TreeColumn52(aCol);
  return mView->GetImageSrc(aRow, col, aResult);
}

NS_IMETHODIMP
TreeView52To153::GetCellValue(int32_t aRow, nsTreeColumn* aCol,
                              nsAString& aResult) {
  nsCOMPtr<nsITreeColumn> col = TreeColumn52(aCol);
  return mView->GetCellValue(aRow, col, aResult);
}

NS_IMETHODIMP
TreeView52To153::GetCellText(int32_t aRow, nsTreeColumn* aCol,
                             nsAString& aResult) {
  nsCOMPtr<nsITreeColumn> col = TreeColumn52(aCol);
  return mView->GetCellText(aRow, col, aResult);
}

NS_IMETHODIMP
TreeView52To153::SetTree(XULTreeElement* aTree) {
  nsCOMPtr<nsITreeBoxObject> tree =
      do_QueryInterface(static_cast<nsINode*>(aTree));
  return mView->SetTree(tree);
}

NS_IMETHODIMP
TreeView52To153::ToggleOpenState(int32_t aIndex) {
  return mView->ToggleOpenState(aIndex);
}

NS_IMETHODIMP
TreeView52To153::CycleHeader(nsTreeColumn* aCol) {
  nsCOMPtr<nsITreeColumn> col = TreeColumn52(aCol);
  return mView->CycleHeader(col);
}

NS_IMETHODIMP
TreeView52To153::SelectionChangedXPCOM() { return mView->SelectionChanged(); }

NS_IMETHODIMP
TreeView52To153::CycleCell(int32_t aRow, nsTreeColumn* aCol) {
  nsCOMPtr<nsITreeColumn> col = TreeColumn52(aCol);
  return mView->CycleCell(aRow, col);
}

NS_IMETHODIMP
TreeView52To153::IsEditable(int32_t aRow, nsTreeColumn* aCol, bool* aResult) {
  nsCOMPtr<nsITreeColumn> col = TreeColumn52(aCol);
  return mView->IsEditable(aRow, col, aResult);
}

NS_IMETHODIMP
TreeView52To153::SetCellValue(int32_t aRow, nsTreeColumn* aCol,
                              const nsAString& aValue) {
  nsCOMPtr<nsITreeColumn> col = TreeColumn52(aCol);
  return mView->SetCellValue(aRow, col, aValue);
}

NS_IMETHODIMP
TreeView52To153::SetCellText(int32_t aRow, nsTreeColumn* aCol,
                             const nsAString& aValue) {
  nsCOMPtr<nsITreeColumn> col = TreeColumn52(aCol);
  return mView->SetCellText(aRow, col, aValue);
}

}  // namespace

already_AddRefed<nsITreeView153> NS_TreeView153(nsITreeView* aView) {
  if (!aView) {
    return nullptr;
  }
  // Script views are always called through their 52 members, so that the
  // view script set stays the one the 52 getters return.
  nsCOMPtr<nsIXPConnectWrappedJS> wrappedJS = do_QueryInterface(aView);
  if (!wrappedJS) {
    if (nsCOMPtr<nsITreeView153> view = do_QueryInterface(aView)) {
      return view.forget();
    }
  }
  return mozilla::MakeAndAddRef<TreeView52To153>(aView);
}

already_AddRefed<nsITreeView> NS_TreeView52(nsITreeView153* aView) {
  if (RefPtr<TreeView52To153> wrapper = do_QueryObject(aView)) {
    return do_AddRef(wrapper->Inner());
  }
  nsCOMPtr<nsITreeView> view = do_QueryInterface(aView);
  return view.forget();
}
