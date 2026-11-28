/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "nsFontFaceList.h"

nsFontFaceList::nsFontFaceList() = default;

nsFontFaceList::~nsFontFaceList() = default;

NS_IMPL_ISUPPORTS(nsFontFaceList, nsIDOMFontFaceList)

NS_IMETHODIMP
nsFontFaceList::Item(uint32_t index, nsIDOMFontFace** _retval) {
  NS_ENSURE_TRUE(index < uint32_t(mFontFaces.Count()), NS_ERROR_INVALID_ARG);
  NS_ADDREF(*_retval = mFontFaces[index]);
  return NS_OK;
}

NS_IMETHODIMP
nsFontFaceList::GetLength(uint32_t* aLength) {
  *aLength = mFontFaces.Count();
  return NS_OK;
}
