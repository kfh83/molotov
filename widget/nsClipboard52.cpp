/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "nsClipboard52.h"

#include "nsITransferable.h"
#include "nsPrimitiveHelpers.h"
#include "nsTArray.h"

nsClipboard52::nsClipboard52(nsIClipboard153* aClipboard)
    : mClipboard(aClipboard) {}

NS_IMPL_ADDREF(nsClipboard52)
NS_IMPL_RELEASE(nsClipboard52)

NS_IMETHODIMP
nsClipboard52::QueryInterface(REFNSIID aIID, void** aResult) {
  if (aIID.Equals(NS_GET_IID(nsIClipboard))) {
    NS_ADDREF_THIS();
    *aResult = static_cast<nsIClipboard*>(this);
    return NS_OK;
  }
  return mClipboard->QueryInterface(aIID, aResult);
}

static nsIClipboard153::ClipboardType ClipboardType52(int32_t aWhichClipboard) {
  return static_cast<nsIClipboard153::ClipboardType>(aWhichClipboard);
}

NS_IMETHODIMP
nsClipboard52::SetData(nsITransferable* aTransferable,
                       nsIClipboardOwner* anOwner, int32_t aWhichClipboard) {
  nsCOMPtr<nsITransferable153> transferable = do_QueryInterface(aTransferable);
  NS_ENSURE_ARG(transferable);
  return mClipboard->SetData(transferable, anOwner,
                             ClipboardType52(aWhichClipboard), nullptr);
}

NS_IMETHODIMP
nsClipboard52::GetData(nsITransferable* aTransferable,
                       int32_t aWhichClipboard) {
  nsCOMPtr<nsITransferable153> transferable = do_QueryInterface(aTransferable);
  NS_ENSURE_ARG(transferable);
  return mClipboard->GetData(transferable, ClipboardType52(aWhichClipboard),
                             nullptr);
}

NS_IMETHODIMP
nsClipboard52::EmptyClipboard(int32_t aWhichClipboard) {
  return mClipboard->EmptyClipboard(ClipboardType52(aWhichClipboard));
}

NS_IMETHODIMP
nsClipboard52::HasDataMatchingFlavors(const char** aFlavorList,
                                      uint32_t aLength,
                                      int32_t aWhichClipboard, bool* _retval) {
  nsTArray<nsCString> flavors(aLength);
  for (uint32_t i = 0; i < aLength; ++i) {
    flavors.AppendElement(nsPrimitiveHelpers::FlavorFrom52(aFlavorList[i]));
  }
  return mClipboard->HasDataMatchingFlavors(
      flavors, ClipboardType52(aWhichClipboard), _retval);
}

NS_IMETHODIMP
nsClipboard52::SupportsSelectionClipboard(bool* _retval) {
  *_retval =
      mClipboard->IsClipboardTypeSupported(nsIClipboard153::kSelectionClipboard);
  return NS_OK;
}

NS_IMETHODIMP
nsClipboard52::SupportsFindClipboard(bool* _retval) {
  *_retval =
      mClipboard->IsClipboardTypeSupported(nsIClipboard153::kFindClipboard);
  return NS_OK;
}
