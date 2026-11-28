/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

// Conversions between the 52 tree view interfaces and their 153 twins.
// Native views and selections implement both twins; script views (52 or 153
// shaped, reaching the engine through the 52 MozTreeView entry point) get a
// wrapper that calls their 52 members.

#ifndef TreeViewAdapters_h_
#define TreeViewAdapters_h_

#include "nsCOMPtr.h"
#include "nsITreeView.h"

class nsIDOMDataTransfer;
class nsITreeBoxObject;
class nsITreeColumn;
class nsITreeColumns;
class nsITreeContentView;
class nsTreeColumn;
class nsTreeColumns;
class nsTreeContentView;

namespace mozilla::dom {
class DataTransfer;
class XULTreeElement;
}  // namespace mozilla::dom

// The 153 view of a 52 tree view.
already_AddRefed<nsITreeView153> NS_TreeView153(nsITreeView* aView);

// The 52 view of a 153 tree view (the wrapped object for script views).
already_AddRefed<nsITreeView> NS_TreeView52(nsITreeView153* aView);

// The objects behind the 52 column, box object and data transfer types (null
// if the argument is not one); the argument keeps them alive.
nsTreeColumn* NS_TreeColumnFrom52(nsITreeColumn* aColumn);
mozilla::dom::XULTreeElement* NS_TreeElementFrom52(nsITreeBoxObject* aTree);
mozilla::dom::DataTransfer* NS_DataTransferFrom52(
    nsIDOMDataTransfer* aDataTransfer);

// Tear-offs answering the 52 tree interfaces for 153 objects, for QI maps
// (unreferenced; the map adds the reference).
nsITreeColumn* NS_NewTreeColumn52(nsTreeColumn* aColumn);
nsITreeColumns* NS_NewTreeColumns52(nsTreeColumns* aColumns);
nsITreeBoxObject* NS_NewTreeBoxObject52(mozilla::dom::XULTreeElement* aTree);
nsITreeContentView* NS_NewTreeContentView52(nsTreeContentView* aView);

// The nsITreeView members whose 52 C++ signature differs from the 153 one,
// for native views implementing both twins: NS_DECL_NSITREEVIEW153 declares
// the shared members, NS_IMPL_NSITREEVIEW52_ADAPTERS forwards these to the
// 153 ones. The selection attribute and the 52-only members are the class's.
#define NS_DECL_NSITREEVIEW52_ADAPTERS                                       \
  NS_IMETHOD GetCellProperties(int32_t aRow, nsITreeColumn* aCol,            \
                               nsAString& aResult) override;                 \
  NS_IMETHOD GetColumnProperties(nsITreeColumn* aCol, nsAString& aResult)    \
      override;                                                              \
  NS_IMETHOD CanDrop(int32_t aIndex, int32_t aOrientation,                   \
                     nsIDOMDataTransfer* aDataTransfer, bool* aResult)       \
      override;                                                              \
  NS_IMETHOD Drop(int32_t aRow, int32_t aOrientation,                        \
                  nsIDOMDataTransfer* aDataTransfer) override;               \
  NS_IMETHOD GetImageSrc(int32_t aRow, nsITreeColumn* aCol,                  \
                         nsAString& aResult) override;                       \
  NS_IMETHOD GetCellValue(int32_t aRow, nsITreeColumn* aCol,                 \
                          nsAString& aResult) override;                      \
  NS_IMETHOD GetCellText(int32_t aRow, nsITreeColumn* aCol,                  \
                         nsAString& aResult) override;                       \
  NS_IMETHOD SetTree(nsITreeBoxObject* aTree) override;                      \
  NS_IMETHOD CycleHeader(nsITreeColumn* aCol) override;                      \
  NS_IMETHOD SelectionChanged() override;                                    \
  NS_IMETHOD CycleCell(int32_t aRow, nsITreeColumn* aCol) override;          \
  NS_IMETHOD IsEditable(int32_t aRow, nsITreeColumn* aCol, bool* aResult)    \
      override;                                                              \
  NS_IMETHOD SetCellValue(int32_t aRow, nsITreeColumn* aCol,                 \
                          const nsAString& aValue) override;                 \
  NS_IMETHOD SetCellText(int32_t aRow, nsITreeColumn* aCol,                  \
                         const nsAString& aValue) override;

#define NS_TREEVIEW52_COLUMN(_col52, _col)               \
  nsTreeColumn* _col = NS_TreeColumnFrom52(_col52);      \
  if (!_col) {                                           \
    return NS_ERROR_INVALID_ARG;                         \
  }

#define NS_IMPL_NSITREEVIEW52_ADAPTERS(_class)                                \
  NS_IMETHODIMP _class::GetCellProperties(int32_t aRow, nsITreeColumn* aCol, \
                                          nsAString& aResult) {              \
    NS_TREEVIEW52_COLUMN(aCol, col)                                          \
    return GetCellProperties(aRow, col, aResult);                            \
  }                                                                          \
  NS_IMETHODIMP _class::GetColumnProperties(nsITreeColumn* aCol,             \
                                            nsAString& aResult) {            \
    NS_TREEVIEW52_COLUMN(aCol, col)                                          \
    return GetColumnProperties(col, aResult);                                \
  }                                                                          \
  NS_IMETHODIMP _class::CanDrop(int32_t aIndex, int32_t aOrientation,        \
                                nsIDOMDataTransfer* aDataTransfer,           \
                                bool* aResult) {                             \
    return CanDrop(aIndex, aOrientation,                                     \
                   NS_DataTransferFrom52(aDataTransfer), aResult);           \
  }                                                                          \
  NS_IMETHODIMP _class::Drop(int32_t aRow, int32_t aOrientation,             \
                             nsIDOMDataTransfer* aDataTransfer) {            \
    return Drop(aRow, aOrientation, NS_DataTransferFrom52(aDataTransfer));   \
  }                                                                          \
  NS_IMETHODIMP _class::GetImageSrc(int32_t aRow, nsITreeColumn* aCol,       \
                                    nsAString& aResult) {                    \
    NS_TREEVIEW52_COLUMN(aCol, col)                                          \
    return GetImageSrc(aRow, col, aResult);                                  \
  }                                                                          \
  NS_IMETHODIMP _class::GetCellValue(int32_t aRow, nsITreeColumn* aCol,      \
                                     nsAString& aResult) {                   \
    NS_TREEVIEW52_COLUMN(aCol, col)                                          \
    return GetCellValue(aRow, col, aResult);                                 \
  }                                                                          \
  NS_IMETHODIMP _class::GetCellText(int32_t aRow, nsITreeColumn* aCol,       \
                                    nsAString& aResult) {                    \
    NS_TREEVIEW52_COLUMN(aCol, col)                                          \
    return GetCellText(aRow, col, aResult);                                  \
  }                                                                          \
  NS_IMETHODIMP _class::SetTree(nsITreeBoxObject* aTree) {                   \
    mozilla::dom::XULTreeElement* tree = NS_TreeElementFrom52(aTree);        \
    if (aTree && !tree) {                                                    \
      return NS_ERROR_INVALID_ARG;                                           \
    }                                                                        \
    return SetTree(tree);                                                    \
  }                                                                          \
  NS_IMETHODIMP _class::CycleHeader(nsITreeColumn* aCol) {                   \
    NS_TREEVIEW52_COLUMN(aCol, col)                                          \
    return CycleHeader(col);                                                 \
  }                                                                          \
  NS_IMETHODIMP _class::SelectionChanged() { return SelectionChangedXPCOM(); } \
  NS_IMETHODIMP _class::CycleCell(int32_t aRow, nsITreeColumn* aCol) {       \
    NS_TREEVIEW52_COLUMN(aCol, col)                                          \
    return CycleCell(aRow, col);                                             \
  }                                                                          \
  NS_IMETHODIMP _class::IsEditable(int32_t aRow, nsITreeColumn* aCol,        \
                                   bool* aResult) {                          \
    NS_TREEVIEW52_COLUMN(aCol, col)                                          \
    return IsEditable(aRow, col, aResult);                                   \
  }                                                                          \
  NS_IMETHODIMP _class::SetCellValue(int32_t aRow, nsITreeColumn* aCol,      \
                                     const nsAString& aValue) {              \
    NS_TREEVIEW52_COLUMN(aCol, col)                                          \
    return SetCellValue(aRow, col, aValue);                                  \
  }                                                                          \
  NS_IMETHODIMP _class::SetCellText(int32_t aRow, nsITreeColumn* aCol,       \
                                    const nsAString& aValue) {               \
    NS_TREEVIEW52_COLUMN(aCol, col)                                          \
    return SetCellText(aRow, col, aValue);                                   \
  }

#endif  // TreeViewAdapters_h_
