/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef nsIndexedDBProtocolHandler_h
#define nsIndexedDBProtocolHandler_h

#include "nsIProtocolHandler.h"
#include "nsISupports.h"
#include "nsWeakReference.h"

class nsIndexedDBProtocolHandler final : public nsIProtocolHandler,
                                         public nsIProtocolHandler153,
                                         public nsSupportsWeakReference {
 public:
  nsIndexedDBProtocolHandler();

 private:
  ~nsIndexedDBProtocolHandler();

  NS_DECL_THREADSAFE_ISUPPORTS
  NS_DECL_NSIPROTOCOLHANDLER153
  NS_DECL_NSIPROTOCOLHANDLER_52ADAPTERS
};

#endif  // nsIndexedDBProtocolHandler_h
