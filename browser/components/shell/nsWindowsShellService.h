/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef nswindowsshellservice_h_
#define nswindowsshellservice_h_

#include "nscore.h"
#include "nsString.h"
#include "nsToolkitShellService.h"
#include "nsIShellService.h"
#include "nsIWindowsShellService.h"

#include <windows.h>
#include <ole2.h>

class nsWindowsShellService : public nsToolkitShellService,
                              public nsIWindowsShellService,
                              public nsIWindowsShellService52 {
  virtual ~nsWindowsShellService();

 public:
  nsWindowsShellService();

  NS_DECL_ISUPPORTS
  NS_DECL_NSISHELLSERVICE
  NS_DECL_NSIWINDOWSSHELLSERVICE
  // nsIShellService52 members that differ from the 153 ones
  // (desktopBackgroundColor serves both twins).
  NS_IMETHOD IsDefaultBrowser(bool aStartupCheck, bool aForAllTypes,
                              bool* aIsDefaultBrowser) override;
  NS_IMETHOD SetDefaultBrowser(bool aClaimAllTypes, bool aForAllUsers) override;
  NS_IMETHOD SetDesktopBackground(nsIDOMElement* aElement,
                                  int32_t aPosition) override;
  NS_IMETHOD OpenApplication(int32_t aApplication) override;
  NS_IMETHOD OpenApplicationWithURI(nsIFile* aApplication,
                                    const nsACString& aURI) override;
  NS_IMETHOD GetDefaultFeedReader(nsIFile** aDefaultFeedReader) override;
  NS_DECL_NSIWINDOWSSHELLSERVICE52

 protected:
  nsresult LaunchControlPanelDefaultsSelectionUI();
};

#endif  // nswindowsshellservice_h_
