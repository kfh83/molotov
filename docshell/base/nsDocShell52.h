/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef nsDocShell52_h__
#define nsDocShell52_h__

// Firefox 52's docshell interfaces (nsIDocShell, nsIDocShellTreeItem,
// nsIDocShellTreeOwner, nsIWebNavigation, nsILoadContext, nsIRefreshURI,
// nsIWebPageDescriptor) for objects that implement the later declarations
// (nsIFoo153). Each class here is a tear-off: the object's QueryInterface
// creates it for the 52 IID, it holds the object strongly, implements the 52
// members in terms of the 153 ones, and forwards every other QueryInterface to
// the object, so COM identity stays the object's.

#include "nsCOMPtr.h"
#include "nsIClipboardCommands.h"
#include "nsIContentViewerContainer.h"
#include "nsIDocCharset.h"
#include "nsIDocShell.h"
#include "nsIDocShellTreeItem.h"
#include "nsIDocShellTreeOwner.h"
#include "nsILoadContext.h"
#include "nsIRefreshURI.h"
#include "nsIScrollable.h"
#include "nsITextScroll.h"
#include "nsIWebNavigation.h"
#include "nsIWebPageDescriptor.h"
#include "mozilla/RefPtr.h"

class nsDocShell;

// 52's docShell.historyID was a 64-bit number; 153's is an nsID. Script
// compares it with the 52 nsISHEntry.docshellID, which uses the same mapping.
inline uint64_t DocShellHistoryID52(const nsID& aID) {
  return (uint64_t(aID.m0) << 32) | (uint64_t(aID.m1) << 16) | aID.m2;
}

// 52 nsIDocShell (with its nsIDocShellTreeItem parent), nsIRefreshURI,
// nsIWebPageDescriptor, nsIScrollable, nsITextScroll, nsIDocCharset,
// nsIContentViewerContainer and nsIClipboardCommands of a docshell.
class nsDocShell52 final : public nsIDocShell,
                           public nsIRefreshURI,
                           public nsIWebPageDescriptor,
                           public nsIScrollable,
                           public nsITextScroll,
                           public nsIDocCharset,
                           public nsIContentViewerContainer,
                           public nsIClipboardCommands {
 public:
  explicit nsDocShell52(nsDocShell* aDocShell);

  NS_DECL_ISUPPORTS
  NS_DECL_NSIDOCSHELL
  NS_DECL_NSIDOCSHELLTREEITEM
  NS_DECL_NSIREFRESHURI
  NS_DECL_NSIWEBPAGEDESCRIPTOR
  NS_DECL_NSISCROLLABLE
  NS_DECL_NSITEXTSCROLL
  NS_DECL_NSICONTENTVIEWERCONTAINER
  NS_DECL_NSICLIPBOARDCOMMANDS

 private:
  ~nsDocShell52();

  RefPtr<nsDocShell> mDocShell;
};

// 52 nsIDocShellTreeItem of a tree item that is not a docshell (nsWebBrowser).
class nsDocShellTreeItem52 final : public nsIDocShellTreeItem {
 public:
  explicit nsDocShellTreeItem52(nsIDocShellTreeItem153* aItem);

  NS_DECL_ISUPPORTS
  NS_DECL_NSIDOCSHELLTREEITEM

 private:
  ~nsDocShellTreeItem52() = default;

  nsCOMPtr<nsIDocShellTreeItem153> mItem;
};

// 52 nsIDocShellTreeOwner of a tree owner.
class nsDocShellTreeOwner52 final : public nsIDocShellTreeOwner {
 public:
  explicit nsDocShellTreeOwner52(nsIDocShellTreeOwner153* aOwner);

  NS_DECL_ISUPPORTS
  NS_DECL_NSIDOCSHELLTREEOWNER

 private:
  ~nsDocShellTreeOwner52() = default;

  nsCOMPtr<nsIDocShellTreeOwner153> mOwner;
};

// 52 nsIWebNavigation of a docshell, nsWebBrowser or windowless browser.
class nsWebNavigation52 final : public nsIWebNavigation {
 public:
  explicit nsWebNavigation52(nsIWebNavigation153* aNavigation);

  NS_DECL_ISUPPORTS
  NS_DECL_NSIWEBNAVIGATION

 private:
  ~nsWebNavigation52() = default;

  nsCOMPtr<nsIWebNavigation153> mNavigation;
};

// 52 nsILoadContext of a load context (docshell, browsing context,
// LoadContext).
class nsLoadContext52 final : public nsILoadContext {
 public:
  explicit nsLoadContext52(nsILoadContext153* aLoadContext);

  NS_DECL_ISUPPORTS
  NS_DECL_NSILOADCONTEXT

 private:
  ~nsLoadContext52() = default;

  nsCOMPtr<nsILoadContext153> mLoadContext;
};

#endif  // nsDocShell52_h__
