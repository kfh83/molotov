/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef __nsFontFaceList_h__
#define __nsFontFaceList_h__

#include "nsCOMArray.h"
#include "nsIDOMFontFaceList.h"
#include "nsIDOMFontFace.h"

class nsFontFaceList final : public nsIDOMFontFaceList {
 public:
  NS_DECL_ISUPPORTS
  NS_DECL_NSIDOMFONTFACELIST

  nsFontFaceList();

  void AppendFace(nsIDOMFontFace* aFace) { mFontFaces.AppendObject(aFace); }

 private:
  ~nsFontFaceList();

  nsCOMArray<nsIDOMFontFace> mFontFaces;
};

#endif  // __nsFontFaceList_h__
