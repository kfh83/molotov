/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef nsMessageLoop_h__
#define nsMessageLoop_h__

#include "nsIMessageLoop.h"

class nsMessageLoop final : public nsIMessageLoop {
 public:
  NS_DECL_ISUPPORTS
  NS_DECL_NSIMESSAGELOOP

 private:
  ~nsMessageLoop() = default;
};

#endif  // nsMessageLoop_h__
