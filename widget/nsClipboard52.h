/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef nsClipboard52_h_
#define nsClipboard52_h_

#include "nsCOMPtr.h"
#include "nsIClipboard.h"

// Firefox 52's nsIClipboard for a clipboard that implements nsIClipboard153.
// A tear-off: the clipboard's QueryInterface creates it for the 52 IID, it
// holds the clipboard strongly and forwards every other QueryInterface to it.
class nsClipboard52 final : public nsIClipboard {
 public:
  explicit nsClipboard52(nsIClipboard153* aClipboard);

  NS_DECL_ISUPPORTS
  NS_DECL_NSICLIPBOARD

 private:
  ~nsClipboard52() = default;

  nsCOMPtr<nsIClipboard153> mClipboard;
};

#endif  // nsClipboard52_h_
