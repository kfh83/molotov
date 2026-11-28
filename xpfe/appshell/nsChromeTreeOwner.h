/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef nsChromeTreeOwner_h_
#define nsChromeTreeOwner_h_

// Helper Classes
#include "nsCOMPtr.h"

// Interfaces Needed
#include "nsIBaseWindow.h"
#include "nsIDocShellTreeOwner.h"
#include "nsIInterfaceRequestor.h"
#include "nsIInterfaceRequestorUtils.h"
#include "nsIWebProgressListener.h"
#include "nsWeakReference.h"

namespace mozilla {
class AppWindow;
}

class nsChromeTreeOwner : public nsIDocShellTreeOwner153,
                          public nsIBaseWindow,
                          public nsIBaseWindow153,
                          public nsIInterfaceRequestor,
                          public nsIWebProgressListener153,
                          public nsSupportsWeakReference {
  friend class mozilla::AppWindow;

 public:
  NS_DECL_ISUPPORTS

  NS_DECL_NSIINTERFACEREQUESTOR
  NS_DECL_NSIBASEWINDOW153
  NS_DECL_NSIBASEWINDOW_52_ADAPTER
  NS_DECL_NSIDOCSHELLTREEOWNER153
  NS_DECL_NSIWEBPROGRESSLISTENER
  NS_DECL_NSIWEBPROGRESSLISTENER153

 protected:
  nsChromeTreeOwner();
  virtual ~nsChromeTreeOwner();

  void AppWindow(mozilla::AppWindow* aAppWindow);
  mozilla::AppWindow* AppWindow();

 protected:
  mozilla::AppWindow* mAppWindow;
};

#endif /* nsChromeTreeOwner_h_ */
