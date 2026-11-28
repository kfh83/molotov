/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef __nsFontFace_h__
#define __nsFontFace_h__

#include "nsIDOMFontFace.h"
#include "mozilla/UniquePtr.h"

namespace mozilla::dom {
class InspectorFontFace;
}  // namespace mozilla::dom

class nsFontFace final : public nsIDOMFontFace {
 public:
  NS_DECL_ISUPPORTS
  NS_DECL_NSIDOMFONTFACE

  explicit nsFontFace(
      mozilla::UniquePtr<mozilla::dom::InspectorFontFace> aFace);

 private:
  ~nsFontFace();

  mozilla::UniquePtr<mozilla::dom::InspectorFontFace> mFace;
};

#endif  // __nsFontFace_h__
