/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef _nsAppShellService_h
#define _nsAppShellService_h

#include "nsIAppShellService.h"
#include "nsIObserver.h"

// Interfaces Needed
#include "AppWindow.h"
#include "nsStringFwd.h"
#include "nsIRemoteTab.h"

// {0099907D-123C-4853-A46A-43098B5FB68C}
#define NS_APPSHELLSERVICE_CID \
  {0x99907d, 0x123c, 0x4853, {0xa4, 0x6a, 0x43, 0x9, 0x8b, 0x5f, 0xb6, 0x8c}}

class nsAppShellService final : public nsIAppShellService,
                                public nsIAppShellService52,
                                public nsIObserver {
 public:
  NS_DECL_ISUPPORTS
  NS_DECL_NSIAPPSHELLSERVICE
  NS_DECL_NSIOBSERVER

  // nsIAppShellService52 members that differ from the 153 ones.
  NS_IMETHOD CreateTopLevelWindow(nsIXULWindow* aParent, nsIURI* aUrl,
                                  uint32_t aChromeMask, int32_t aInitialWidth,
                                  int32_t aInitialHeight,
                                  nsITabParent* aOpeningTab,
                                  mozIDOMWindowProxy* aOpenerWindow,
                                  nsIXULWindow** aResult) override;
  NS_IMETHOD CreateWindowlessBrowser(bool aIsChrome,
                                     nsIWindowlessBrowser52** aResult) override;
  NS_IMETHOD GetHiddenWindow(nsIXULWindow** aHiddenWindow) override;
  NS_IMETHOD GetHiddenPrivateWindow(nsIXULWindow** aHiddenWindow) override;
  NS_IMETHOD GetHiddenPrivateDOMWindow(
      mozIDOMWindowProxy** aHiddenDOMWindow) override;
  NS_IMETHOD GetApplicationProvidedHiddenWindow(bool* aResult) override;
  NS_IMETHOD RegisterTopLevelWindow(nsIXULWindow* aWindow) override;
  NS_IMETHOD UnregisterTopLevelWindow(nsIXULWindow* aWindow) override;
  NS_IMETHOD GetHasHiddenPrivateWindow(bool* aResult) override;
  NS_IMETHOD StartEventLoopLagTracking(bool* aResult) override;
  NS_IMETHOD StopEventLoopLagTracking() override;

  nsAppShellService();

 protected:
  ~nsAppShellService();

  nsresult JustCreateTopWindow(nsIAppWindow* aParent, nsIURI* aUrl,
                               uint32_t aChromeMask, int32_t aInitialWidth,
                               int32_t aInitialHeight, bool aIsHiddenWindow,
                               mozilla::AppWindow** aResult);
  uint32_t CalculateWindowZLevel(nsIAppWindow* aParent, uint32_t aChromeMask);

  RefPtr<mozilla::AppWindow> mHiddenWindow;
  bool mXPCOMWillShutDown;
  bool mXPCOMShuttingDown;
  uint16_t mModalWindowCount;
  uint32_t mScreenId;
};

#endif
