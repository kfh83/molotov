/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef GeckoViewContentProtocolHandler_h_
#define GeckoViewContentProtocolHandler_h_

#include "nsIProtocolHandler.h"
#include "nsWeakReference.h"

class nsIURIMutator;

class GeckoViewContentProtocolHandler : public nsIProtocolHandler,
                                        public nsIProtocolHandler153,
                                        public nsSupportsWeakReference {
  virtual ~GeckoViewContentProtocolHandler() = default;

 public:
  NS_DECL_THREADSAFE_ISUPPORTS
  NS_DECL_NSIPROTOCOLHANDLER153
  NS_DECL_NSIPROTOCOLHANDLER_52ADAPTERS

  GeckoViewContentProtocolHandler() = default;

  [[nodiscard]] nsresult Init();
};

#endif  // !GeckoViewContentProtocolHandler_h_
