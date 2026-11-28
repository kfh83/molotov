/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef WinTaskbar_h_
#define WinTaskbar_h_

#include <windows.h>
#include <shobjidl.h>
#undef LogSeverity  // SetupAPI.h #defines this as DWORD
#include "nsIWinTaskbar.h"

namespace mozilla {
namespace widget {

class WinTaskbar final : public nsIWinTaskbar, public nsIWinTaskbar153 {
  ~WinTaskbar();

 public:
  WinTaskbar();

  NS_DECL_THREADSAFE_ISUPPORTS
  NS_DECL_NSIWINTASKBAR153

  // nsIWinTaskbar (52) members whose signatures differ from nsIWinTaskbar153.
  NS_IMETHOD CreateTaskbarTabPreview(nsIDocShell* shell,
                                     nsITaskbarPreviewController* controller,
                                     nsITaskbarTabPreview** _retval) override;
  NS_IMETHOD GetTaskbarWindowPreview(nsIDocShell* shell,
                                     nsITaskbarWindowPreview** _retval) override;
  NS_IMETHOD GetTaskbarProgress(nsIDocShell* shell,
                                nsITaskbarProgress** _retval) override;
  NS_IMETHOD GetOverlayIconController(
      nsIDocShell* shell, nsITaskbarOverlayIconController** _retval) override;
  NS_IMETHOD CreateJumpListBuilder(nsIJumpListBuilder** _retval) override;
  NS_IMETHOD PrepareFullScreen(mozIDOMWindow* aWindow,
                               bool aFullScreen) override;
  NS_IMETHOD PrepareFullScreenHWND(void* aWindow, bool aFullScreen) override;

  static bool GenerateAppUserModelID(nsAString& aAppUserModelId,
                                     bool aPrivateBrowsing = false);
  // Registers the global app user model id for the instance.
  // See comments in WinTaskbar.cpp for more information.
  static bool RegisterAppUserModelID();
  static bool GetAppUserModelID(nsAString& aDefaultGroupId,
                                bool aPrivateBrowsing = false);

 private:
  bool Initialize();
  nsresult DoCreateTaskbarTabPreview(nsIDocShell153* shell,
                                     nsITaskbarPreviewController* controller,
                                     nsITaskbarTabPreview** _retval);

  ITaskbarList4* mTaskbar;
};

}  // namespace widget
}  // namespace mozilla

#endif /* WinTaskbar_h_ */
