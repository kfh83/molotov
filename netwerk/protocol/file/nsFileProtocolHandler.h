/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef nsFileProtocolHandler_h_
#define nsFileProtocolHandler_h_

#include "nsIFileProtocolHandler.h"
#include "nsWeakReference.h"

class nsIURIMutator;

class nsFileProtocolHandler : public nsIFileProtocolHandler,
                              public nsIFileProtocolHandler153,
                              public nsSupportsWeakReference {
  virtual ~nsFileProtocolHandler() = default;

 public:
  NS_DECL_THREADSAFE_ISUPPORTS
  NS_DECL_NSIPROTOCOLHANDLER153
  NS_DECL_NSIPROTOCOLHANDLER_52ADAPTERS
  // Serves nsIFileProtocolHandler too: its members have the same C++
  // signatures.
  NS_DECL_NSIFILEPROTOCOLHANDLER153

  nsFileProtocolHandler() = default;

  [[nodiscard]] nsresult Init();
};

#endif  // !nsFileProtocolHandler_h_
