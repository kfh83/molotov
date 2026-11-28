/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef nsWebBrowser_h_
#define nsWebBrowser_h_

// Local Includes
#include "nsDocShellTreeOwner.h"

// Core Includes
#include "nsCOMPtr.h"
#include "nsCycleCollectionParticipant.h"

// Interfaces needed
#include "nsIBaseWindow.h"
#include "nsIDocShell.h"
#include "nsIDocShellTreeItem.h"
#include "nsIInterfaceRequestor.h"
#include "nsIInterfaceRequestorUtils.h"
#include "nsIWidget.h"
#include "nsIWebProgress.h"
#include "nsIWebBrowser.h"
#include "nsIWebNavigation.h"
#include "nsIWebBrowserPersist.h"
#include "nsIWindowWatcher.h"
#include "nsIPrintSettings.h"
#include "nsIWidgetListener.h"

#include "mozilla/BasePrincipal.h"
#include "nsTArray.h"
#include "nsIWeakReferenceUtils.h"

class nsIOpenWindowInfo;

class nsWebBrowserInitInfo {
 public:
  // nsIBaseWindow Stuff
  int32_t x;
  int32_t y;
  int32_t cx;
  int32_t cy;
  bool visible;
  nsString name;
};

//  {cda5863a-aa9c-411e-be49-ea0d525ab4b5} -
#define NS_WEBBROWSER_CID \
  {0xcda5863a, 0xaa9c, 0x411e, {0xbe, 0x49, 0xea, 0x0d, 0x52, 0x5a, 0xb4, 0xb5}}

class mozIDOMWindowProxy;
class nsDocShell;

namespace mozilla {
namespace dom {
class WindowGlobalChild;
}  // namespace dom
}  // namespace mozilla

class nsWebBrowser final : public nsIWebBrowser,
                           public nsIWebBrowser52,
                           public nsIWebNavigation153,
                           public nsIDocShellTreeItem153,
                           public nsIBaseWindow,
                           public nsIBaseWindow153,
                           public nsIInterfaceRequestor,
                           public nsIWebBrowserPersist,
                           public nsIWebBrowserPersist153,
                           public nsIWebProgressListener153,
                           public nsSupportsWeakReference {
  friend class nsDocShellTreeOwner;

 public:
  NS_DECL_CYCLE_COLLECTING_ISUPPORTS
  NS_DECL_CYCLE_COLLECTION_CLASS_AMBIGUOUS(nsWebBrowser, nsIWebBrowser)

  NS_DECL_NSIBASEWINDOW153
  NS_DECL_NSIBASEWINDOW_52_ADAPTER
  NS_DECL_NSIDOCSHELLTREEITEM153
  NS_DECL_NSIINTERFACEREQUESTOR
  NS_DECL_NSIWEBBROWSER
  // nsIWebBrowser52 members that differ from the 153 ones.
  NS_IMETHOD AddWebBrowserListener(nsIWeakReference* aListener,
                                   const nsIID& aIID) override;
  NS_IMETHOD RemoveWebBrowserListener(nsIWeakReference* aListener,
                                      const nsIID& aIID) override;
  NS_IMETHOD GetContainerWindow(nsIWebBrowserChrome52** aTopWindow) override;
  NS_IMETHOD SetContainerWindow(nsIWebBrowserChrome52* aTopWindow) override;
  NS_IMETHOD GetParentURIContentListener(
      nsIURIContentListener** aParentContentListener) override;
  NS_IMETHOD SetParentURIContentListener(
      nsIURIContentListener* aParentContentListener) override;
  NS_IMETHOD GetIsActive(bool* aIsActive) override;
  NS_IMETHOD SetIsActive(bool aIsActive) override;
  NS_DECL_NSIWEBNAVIGATION153
  NS_DECL_NSIWEBBROWSERPERSIST153
  // nsIWebBrowserPersist; the other members serve both twins.
  NS_IMETHOD SaveURI(nsIURI* aURI, nsISupports* aCacheKey, nsIURI* aReferrer,
                     uint32_t aReferrerPolicy, nsIInputStream* aPostData,
                     const char* aExtraHeaders, nsISupports* aFile,
                     nsILoadContext* aPrivacyContext) override;
  NS_IMETHOD SavePrivacyAwareURI(nsIURI* aURI, nsISupports* aCacheKey,
                                 nsIURI* aReferrer, uint32_t aReferrerPolicy,
                                 nsIInputStream* aPostData,
                                 const char* aExtraHeaders, nsISupports* aFile,
                                 bool aIsPrivate) override;
  NS_DECL_NSICANCELABLE
  NS_DECL_NSIWEBPROGRESSLISTENER
  NS_DECL_NSIWEBPROGRESSLISTENER153

  void SetAllowDNSPrefetch(bool aAllowPrefetch);
  // TODO: Convert FocusDeactivate() to MOZ_CAN_RUN_SCRIPT
  MOZ_CAN_RUN_SCRIPT_BOUNDARY void FocusActivate(uint64_t aActionId);
  // TODO: Convert FocusDeactivate() to MOZ_CAN_RUN_SCRIPT
  MOZ_CAN_RUN_SCRIPT_BOUNDARY void FocusDeactivate(uint64_t aActionId);
  void SetWillChangeProcess();

  static nsresult Create(nsIWebBrowserChrome* aContainerWindow,
                         nsIWidget* aParentWidget,
                         mozilla::dom::BrowsingContext* aBrowsingContext,
                         mozilla::dom::WindowGlobalChild* aInitialWindowChild,
                         nsIOpenWindowInfo* aOpenWindowInfo,
                         nsWebBrowser** aWebBrowser);

 protected:
  virtual ~nsWebBrowser();
  void InternalDestroy();

  void SetDocShell(nsDocShell* aDocShell);
  void EnsureDocShellTreeOwner();

  nsIWidget* EnsureWidget();
  explicit nsWebBrowser(int aItemType);

 protected:
  RefPtr<nsDocShellTreeOwner> mDocShellTreeOwner;
  RefPtr<nsDocShell> mDocShell;
  mozilla::OriginAttributes mOriginAttributes;

  nsCOMPtr<nsIWindowWatcher> mWWatch;
  const uint32_t mContentType;
  bool mShouldEnableHistory;
  bool mWillChangeProcess;
  nsIWebProgressListener* mProgressListener;

  nsCOMPtr<nsIPrintSettings> mPrintSettings;

  // cached background color
  nscolor mBackgroundColor;

  // persistence object
  nsCOMPtr<nsIWebBrowserPersist153> mPersist;
  uint32_t mPersistCurrentState;
  nsresult mPersistResult;
  uint32_t mPersistFlags;

  // Weak Reference interfaces...
  nsIWidget* mParentWidget;
};

#endif /* nsWebBrowser_h_ */
