/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef nsContentTreeOwner_h_
#define nsContentTreeOwner_h_

// Helper Classes
#include "nsCOMPtr.h"
#include "nsString.h"

// Interfaces Needed
#include "nsIBaseWindow.h"
#include "nsIDocShellTreeOwner.h"
#include "nsIInterfaceRequestor.h"
#include "nsIInterfaceRequestorUtils.h"
#include "nsIWebBrowserChrome3.h"
#include "nsIWindowProvider.h"
#include "nsWeakReference.h"

namespace mozilla {
class AppWindow;
}
class nsIXULBrowserWindow52;
class nsSiteWindow;

class nsContentTreeOwner final : public nsIDocShellTreeOwner153,
                                 public nsIBaseWindow,
                                 public nsIBaseWindow153,
                                 public nsIInterfaceRequestor,
                                 public nsIWebBrowserChrome,
                                 public nsIWebBrowserChrome3,
                                 public nsIWindowProvider,
                                 public nsIWindowProvider52,
                                 public nsSupportsWeakReference {
  friend class mozilla::AppWindow;
  friend class nsSiteWindow;

 public:
  NS_DECL_ISUPPORTS

  NS_DECL_NSIBASEWINDOW153
  NS_DECL_NSIBASEWINDOW_52_ADAPTER
  NS_DECL_NSIDOCSHELLTREEOWNER153
  NS_DECL_NSIINTERFACEREQUESTOR
  NS_DECL_NSIWINDOWPROVIDER

  /* nsIWebBrowserChrome (Get/SetDimensions overlap with nsIBaseWindow) */
  NS_IMETHOD SetLinkStatus(const nsAString& status) override;
  NS_IMETHOD GetChromeFlags(uint32_t* aChromeFlags) override;
  NS_IMETHOD SetChromeFlags(uint32_t aChromeFlags) override;
  NS_IMETHOD ShowAsModal() override;
  NS_IMETHOD IsWindowModal(bool* _retval) override;
  NS_IMETHOD Blur() override;

  // nsIWebBrowserChrome52 members that differ from the 153 ones.
  NS_IMETHOD SetStatus(uint32_t aStatusType, const char16_t* aStatus) override;
  NS_IMETHOD GetWebBrowser(nsIWebBrowser52** aWebBrowser) override;
  NS_IMETHOD SetWebBrowser(nsIWebBrowser52* aWebBrowser) override;
  NS_IMETHOD DestroyBrowserWindow() override;
  NS_IMETHOD SizeBrowserTo(int32_t aCX, int32_t aCY) override;
  NS_IMETHOD ExitModalEventLoop(nsresult aStatus) override;

  NS_DECL_NSIWEBBROWSERCHROME2
  NS_DECL_NSIWEBBROWSERCHROME3
  NS_DECL_NSIWINDOWPROVIDER52

 protected:
  explicit nsContentTreeOwner(bool fPrimary);
  virtual ~nsContentTreeOwner();

  void AppWindow(mozilla::AppWindow* aAppWindow);
  mozilla::AppWindow* AppWindow();
  already_AddRefed<nsIXULBrowserWindow52> GetXULBrowserWindow52();

 protected:
  mozilla::AppWindow* mAppWindow;
  bool mPrimary;
  nsSiteWindow* mSiteWindow;
};

#endif /* nsContentTreeOwner_h_ */
