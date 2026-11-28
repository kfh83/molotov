/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef nsSecureBrowserUIImpl_h
#define nsSecureBrowserUIImpl_h

#include "nsCOMPtr.h"
#include "nsISSLStatusProvider.h"
#include "nsISecureBrowserUI.h"
#include "nsITransportSecurityInfo.h"
#include "nsIWebProgressListener.h"
#include "nsWeakReference.h"

class nsITransportSecurityInfo;
class nsIChannel;

namespace mozilla {
namespace dom {
class Document;
class WindowGlobalParent;
class CanonicalBrowsingContext;
}  // namespace dom
}  // namespace mozilla

#define NS_SECURE_BROWSER_UI_CID \
  {0xcc75499a, 0x1dd1, 0x11b2, {0x8a, 0x82, 0xca, 0x41, 0x0a, 0xc9, 0x07, 0xb8}}

class nsSecureBrowserUI : public nsISecureBrowserUI,
                          public nsISecureBrowserUI153,
                          public nsISSLStatusProvider,
                          public nsSupportsWeakReference {
 public:
  explicit nsSecureBrowserUI(
      mozilla::dom::CanonicalBrowsingContext* aBrowsingContext);
  // For @mozilla.org/secure_browser_ui;1 (52); bound by Init/SetDocShell.
  nsSecureBrowserUI();

  NS_DECL_ISUPPORTS
  NS_DECL_NSISECUREBROWSERUI153
  // nsISecureBrowserUI (52); GetState is declared above.
  NS_IMETHOD Init(mozIDOMWindowProxy* aWindow) override;
  NS_IMETHOD SetDocShell(nsIDocShell* aDocShell) override;
  NS_DECL_NSISSLSTATUSPROVIDER

  void RecomputeSecurityFlags();

 protected:
  virtual ~nsSecureBrowserUI() = default;

  mozilla::dom::WindowGlobalParent* GetCurrentWindow();

  uint32_t mState;
  uint64_t mBrowsingContextId;
  // Created by contract ID rather than owned by a CanonicalBrowsingContext.
  const bool mStandalone;
};

#endif  // nsSecureBrowserUIImpl_h
