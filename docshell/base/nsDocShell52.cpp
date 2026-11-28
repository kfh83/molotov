/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "nsDocShell52.h"

#include "mozilla/BasePrincipal.h"
#include "mozilla/Encoding.h"
#include "mozilla/PresShell.h"
#include "mozilla/dom/BrowsingContext.h"
#include "mozilla/dom/CanonicalBrowsingContext.h"
#include "mozilla/ContentBlockingLog.h"
#include "mozilla/dom/Document.h"
#include "mozilla/dom/Element.h"
#include "mozilla/dom/EventTarget.h"
#include "mozilla/dom/LoadURIOptionsBinding.h"
#include "mozilla/dom/ReferrerInfo.h"
#include "mozilla/dom/ScriptSettings.h"
#include "mozilla/dom/SessionHistoryEntry.h"
#include "mozilla/dom/WindowGlobalParent.h"
#include "nsArrayEnumerator.h"
#include "nsCOMArray.h"
#include "nsCommandManager.h"
#include "nsContentUtils.h"
#include "nsDocShell.h"
#include "nsIBrowserChild.h"
#include "nsIContentViewer.h"
#include "nsIDOMDocument.h"
#include "nsIEditor.h"
#include "nsIDOMElement.h"
#include "nsIDOMEventTarget.h"
#include "nsIDOMStorage.h"
#include "nsIDocShellLoadInfo.h"
#include "nsIDocumentViewer.h"
#include "nsIEditingSession.h"
#include "nsIHttpChannel.h"
#include "nsIInterfaceRequestorUtils.h"
#include "nsIRemoteTab.h"
#include "nsISHEntry.h"
#include "nsISHistory.h"
#include "nsISecureBrowserUI.h"
#include "nsITabChild.h"
#include "nsITabParent.h"
#include "nsIWebBrowserPrint.h"
#include "nsIWebProgressListener.h"
#include "nsPresContext.h"
#include "xpcpublic.h"

using namespace mozilla;
using namespace mozilla::dom;

// 52's nsIWebNavigation.LOAD_FLAGS_ALLOW_MIXED_CONTENT.
static constexpr uint32_t kLoadFlagsAllowMixedContent52 = 0x2000;
// 52's nsIHttpChannel.REFERRER_POLICY_UNSET.
static constexpr uint32_t kReferrerPolicyUnset52 = UINT32_MAX;
// 52's nsIScriptSecurityManager.NO_APP_ID.
static constexpr uint32_t kNoAppId52 = 0;

// The browsing context behind a navigation object: a docshell or
// nsWebBrowser (tree items), or a windowless browser (which hands out its
// docshell).
static already_AddRefed<BrowsingContext> BrowsingContext52(
    nsIWebNavigation153* aNavigation) {
  nsCOMPtr<nsIDocShellTreeItem153> item = do_QueryInterface(aNavigation);
  if (!item) {
    nsCOMPtr<nsIInterfaceRequestor> requestor = do_QueryInterface(aNavigation);
    nsCOMPtr<nsIDocShell153> docShell = do_GetInterface(requestor);
    item = docShell;
  }
  RefPtr<BrowsingContext> bc = item ? item->GetBrowsingContext() : nullptr;
  return bc.forget();
}

//*****************************************************************************
// 52 nsIDocShellTreeItem in terms of nsIDocShellTreeItem153
//*****************************************************************************

namespace {

// Hands out the 52 twin of a 153 object (or of any object answering it).
template <class T52>
nsresult Out52(nsISupports* aObject, T52** aResult) {
  NS_ENSURE_ARG_POINTER(aResult);
  nsCOMPtr<T52> result = do_QueryInterface(aObject);
  result.forget(aResult);
  return NS_OK;
}

nsresult TreeItemSetItemType52(nsIDocShellTreeItem153* aItem,
                               int32_t aItemType) {
  // 153 fixes the type when the browsing context is created.
  int32_t itemType = aItem->ItemType();
  return itemType == aItemType ? NS_OK : NS_ERROR_NOT_IMPLEMENTED;
}

nsresult TreeItemFindChildWithName52(nsIDocShellTreeItem153* aItem,
                                     const nsAString& aName, bool aRecurse,
                                     bool aSameType,
                                     nsIDocShellTreeItem153* aRequestor,
                                     nsIDocShellTreeItem153** aResult) {
  *aResult = nullptr;
  if (aName.IsEmpty()) {
    return NS_OK;
  }
  int32_t ourType = aItem->ItemType();
  int32_t count = 0;
  aItem->GetInProcessChildCount(&count);
  for (int32_t i = 0; i < count; i++) {
    nsCOMPtr<nsIDocShellTreeItem153> child;
    aItem->GetInProcessChildAt(i, getter_AddRefs(child));
    if (!child) {
      continue;
    }
    int32_t childType = child->ItemType();
    if (aSameType && childType != ourType) {
      continue;
    }
    bool nameEquals = false;
    child->NameEquals(aName, &nameEquals);
    if (nameEquals) {
      child.forget(aResult);
      return NS_OK;
    }
    // Only ask children of our own type to search further, and never the
    // child that asked us.
    if (childType != ourType || !aRecurse || child == aRequestor) {
      continue;
    }
    TreeItemFindChildWithName52(child, aName, aRecurse, aSameType, aItem,
                                aResult);
    if (*aResult) {
      return NS_OK;
    }
  }
  return NS_OK;
}

nsresult TreeItemFindItemWithName52(nsIDocShellTreeItem153* aItem,
                                    const nsAString& aName,
                                    nsIDocShellTreeItem** aResult) {
  NS_ENSURE_ARG_POINTER(aResult);
  *aResult = nullptr;
  nsCOMPtr<nsIDocShellTreeItem153> found;
  if (aName.IsEmpty() || aName.LowerCaseEqualsLiteral("_blank")) {
    return NS_OK;
  }
  if (aName.LowerCaseEqualsLiteral("_self")) {
    found = aItem;
  } else if (aName.LowerCaseEqualsLiteral("_parent")) {
    aItem->GetInProcessSameTypeParent(getter_AddRefs(found));
    if (!found) {
      found = aItem;
    }
  } else if (aName.LowerCaseEqualsLiteral("_top")) {
    aItem->GetInProcessSameTypeRootTreeItem(getter_AddRefs(found));
  } else if (aName.LowerCaseEqualsLiteral("_content") ||
             aName.EqualsLiteral("_main")) {
    nsCOMPtr<nsIDocShellTreeOwner153> owner;
    aItem->GetTreeOwner(getter_AddRefs(owner));
    if (owner) {
      owner->GetPrimaryContentShell(getter_AddRefs(found));
    }
  } else {
    // 52 searched this item, its children, its ancestors' subtrees and then
    // other windows through the tree owner; the browsing context tree covers
    // the first three.
    RefPtr<BrowsingContext> bc = aItem->GetBrowsingContext();
    if (bc) {
      RefPtr<BrowsingContext> target =
          bc->Top()->FindWithNameInSubtree(aName, nullptr);
      if (target) {
        found = target->GetDocShell();
      }
    }
  }
  return Out52(found, aResult);
}

}  // namespace

#define NS_IMPL_DOCSHELLTREEITEM_52(_class, _item)                          \
  NS_IMETHODIMP                                                             \
  _class::SetItemType(int32_t aItemType) {                                  \
    return TreeItemSetItemType52(_item, aItemType);                         \
  }                                                                         \
  NS_IMETHODIMP                                                             \
  _class::GetParent(nsIDocShellTreeItem** aParent) {                        \
    nsCOMPtr<nsIDocShellTreeItem153> item;                                  \
    _item->GetInProcessParent(getter_AddRefs(item));                        \
    return Out52(item, aParent);                                            \
  }                                                                         \
  NS_IMETHODIMP                                                             \
  _class::GetSameTypeParent(nsIDocShellTreeItem** aParent) {                \
    nsCOMPtr<nsIDocShellTreeItem153> item;                                  \
    _item->GetInProcessSameTypeParent(getter_AddRefs(item));                \
    return Out52(item, aParent);                                            \
  }                                                                         \
  NS_IMETHODIMP                                                             \
  _class::GetRootTreeItem(nsIDocShellTreeItem** aRoot) {                    \
    nsCOMPtr<nsIDocShellTreeItem153> item;                                  \
    _item->GetInProcessRootTreeItem(getter_AddRefs(item));                  \
    return Out52(item, aRoot);                                              \
  }                                                                         \
  NS_IMETHODIMP                                                             \
  _class::GetSameTypeRootTreeItem(nsIDocShellTreeItem** aRoot) {            \
    nsCOMPtr<nsIDocShellTreeItem153> item;                                  \
    _item->GetInProcessSameTypeRootTreeItem(getter_AddRefs(item));          \
    return Out52(item, aRoot);                                              \
  }                                                                         \
  NS_IMETHODIMP                                                             \
  _class::FindItemWithName(const nsAString& aName, nsISupports* aRequestor, \
                           nsIDocShellTreeItem* aOriginalRequestor,         \
                           nsIDocShellTreeItem** aResult) {                 \
    return TreeItemFindItemWithName52(_item, aName, aResult);               \
  }                                                                         \
  NS_IMETHODIMP                                                             \
  _class::GetTreeOwner(nsIDocShellTreeOwner** aTreeOwner) {                 \
    nsCOMPtr<nsIDocShellTreeOwner153> owner;                                \
    _item->GetTreeOwner(getter_AddRefs(owner));                             \
    return Out52(owner, aTreeOwner);                                        \
  }                                                                         \
  NS_IMETHODIMP                                                             \
  _class::SetTreeOwner(nsIDocShellTreeOwner* aTreeOwner) {                  \
    nsCOMPtr<nsIDocShellTreeOwner153> owner = do_QueryInterface(aTreeOwner);\
    if (aTreeOwner && !owner) {                                             \
      return NS_ERROR_INVALID_ARG;                                          \
    }                                                                       \
    return _item->SetTreeOwner(owner);                                      \
  }                                                                         \
  NS_IMETHODIMP                                                             \
  _class::GetChildCount(int32_t* aChildCount) {                             \
    return _item->GetInProcessChildCount(aChildCount);                      \
  }                                                                         \
  NS_IMETHODIMP                                                             \
  _class::AddChild(nsIDocShellTreeItem* aChild) {                           \
    nsCOMPtr<nsIDocShellTreeItem153> child = do_QueryInterface(aChild);     \
    NS_ENSURE_ARG(child);                                                   \
    return _item->AddChild(child);                                          \
  }                                                                         \
  NS_IMETHODIMP                                                             \
  _class::RemoveChild(nsIDocShellTreeItem* aChild) {                        \
    nsCOMPtr<nsIDocShellTreeItem153> child = do_QueryInterface(aChild);     \
    NS_ENSURE_ARG(child);                                                   \
    return _item->RemoveChild(child);                                       \
  }                                                                         \
  NS_IMETHODIMP                                                             \
  _class::GetChildAt(int32_t aIndex, nsIDocShellTreeItem** aChild) {        \
    nsCOMPtr<nsIDocShellTreeItem153> child;                                 \
    nsresult rv = _item->GetInProcessChildAt(aIndex, getter_AddRefs(child));\
    NS_ENSURE_SUCCESS(rv, rv);                                              \
    return Out52(child, aChild);                                            \
  }                                                                         \
  NS_IMETHODIMP                                                             \
  _class::FindChildWithName(const nsAString& aName, bool aRecurse,          \
                            bool aSameType,                                 \
                            nsIDocShellTreeItem* aRequestor,                \
                            nsIDocShellTreeItem* aOriginalRequestor,        \
                            nsIDocShellTreeItem** aResult) {                \
    NS_ENSURE_ARG_POINTER(aResult);                                         \
    nsCOMPtr<nsIDocShellTreeItem153> requestor =                            \
        do_QueryInterface(aRequestor);                                      \
    nsCOMPtr<nsIDocShellTreeItem153> found;                                 \
    TreeItemFindChildWithName52(_item, aName, aRecurse, aSameType,          \
                                requestor, getter_AddRefs(found));          \
    return Out52(found, aResult);                                           \
  }

//*****************************************************************************
// nsDocShell52
//*****************************************************************************

nsDocShell52::nsDocShell52(nsDocShell* aDocShell) : mDocShell(aDocShell) {}

nsDocShell52::~nsDocShell52() = default;

NS_IMPL_ADDREF(nsDocShell52)
NS_IMPL_RELEASE(nsDocShell52)

NS_IMETHODIMP
nsDocShell52::QueryInterface(REFNSIID aIID, void** aResult) {
  nsISupports* found = nullptr;
  if (aIID.Equals(NS_GET_IID(nsIDocShell))) {
    found = static_cast<nsIDocShell*>(this);
  } else if (aIID.Equals(NS_GET_IID(nsIDocShellTreeItem))) {
    found = static_cast<nsIDocShellTreeItem*>(this);
  } else if (aIID.Equals(NS_GET_IID(nsIRefreshURI))) {
    found = static_cast<nsIRefreshURI*>(this);
  } else if (aIID.Equals(NS_GET_IID(nsIWebPageDescriptor))) {
    found = static_cast<nsIWebPageDescriptor*>(this);
  }
  if (found) {
    NS_ADDREF(found);
    *aResult = found;
    return NS_OK;
  }
  return mDocShell->QueryInterface(aIID, aResult);
}

// Members both declarations share.
NS_IMETHODIMP
nsDocShell52::AddState(JS::Handle<JS::Value> aData, const nsAString& aTitle, const nsAString& aURL, bool aReplace, JSContext* cx) {
  return mDocShell->AddState(aData, aTitle, aURL, aReplace, cx);
}

NS_IMETHODIMP
nsDocShell52::PrepareForNewContentModel() {
  return mDocShell->PrepareForNewContentModel();
}

NS_IMETHODIMP
nsDocShell52::GetCustomUserAgent(nsAString& aCustomUserAgent) {
  return mDocShell->GetCustomUserAgent(aCustomUserAgent);
}

NS_IMETHODIMP
nsDocShell52::SetCustomUserAgent(const nsAString& aCustomUserAgent) {
  return mDocShell->SetCustomUserAgent(aCustomUserAgent);
}

NS_IMETHODIMP
nsDocShell52::GetAllowMetaRedirects(bool *aAllowMetaRedirects) {
  return mDocShell->GetAllowMetaRedirects(aAllowMetaRedirects);
}

NS_IMETHODIMP
nsDocShell52::SetAllowMetaRedirects(bool aAllowMetaRedirects) {
  return mDocShell->SetAllowMetaRedirects(aAllowMetaRedirects);
}

NS_IMETHODIMP
nsDocShell52::GetAllowSubframes(bool *aAllowSubframes) {
  return mDocShell->GetAllowSubframes(aAllowSubframes);
}

NS_IMETHODIMP
nsDocShell52::SetAllowSubframes(bool aAllowSubframes) {
  return mDocShell->SetAllowSubframes(aAllowSubframes);
}

NS_IMETHODIMP
nsDocShell52::GetAllowImages(bool *aAllowImages) {
  return mDocShell->GetAllowImages(aAllowImages);
}

NS_IMETHODIMP
nsDocShell52::SetAllowImages(bool aAllowImages) {
  return mDocShell->SetAllowImages(aAllowImages);
}

NS_IMETHODIMP
nsDocShell52::GetAllowMedia(bool *aAllowMedia) {
  return mDocShell->GetAllowMedia(aAllowMedia);
}

NS_IMETHODIMP
nsDocShell52::SetAllowMedia(bool aAllowMedia) {
  return mDocShell->SetAllowMedia(aAllowMedia);
}

NS_IMETHODIMP
nsDocShell52::GetAllowDNSPrefetch(bool *aAllowDNSPrefetch) {
  return mDocShell->GetAllowDNSPrefetch(aAllowDNSPrefetch);
}

NS_IMETHODIMP
nsDocShell52::SetAllowDNSPrefetch(bool aAllowDNSPrefetch) {
  return mDocShell->SetAllowDNSPrefetch(aAllowDNSPrefetch);
}

NS_IMETHODIMP
nsDocShell52::GetAllowWindowControl(bool *aAllowWindowControl) {
  return mDocShell->GetAllowWindowControl(aAllowWindowControl);
}

NS_IMETHODIMP
nsDocShell52::SetAllowWindowControl(bool aAllowWindowControl) {
  return mDocShell->SetAllowWindowControl(aAllowWindowControl);
}

NS_IMETHODIMP
nsDocShell52::GetAllowContentRetargeting(bool *aAllowContentRetargeting) {
  return mDocShell->GetAllowContentRetargeting(aAllowContentRetargeting);
}

NS_IMETHODIMP
nsDocShell52::SetAllowContentRetargeting(bool aAllowContentRetargeting) {
  return mDocShell->SetAllowContentRetargeting(aAllowContentRetargeting);
}

NS_IMETHODIMP
nsDocShell52::GetAllowContentRetargetingOnChildren(bool *aAllowContentRetargetingOnChildren) {
  return mDocShell->GetAllowContentRetargetingOnChildren(aAllowContentRetargetingOnChildren);
}

NS_IMETHODIMP
nsDocShell52::SetAllowContentRetargetingOnChildren(bool aAllowContentRetargetingOnChildren) {
  return mDocShell->SetAllowContentRetargetingOnChildren(aAllowContentRetargetingOnChildren);
}

NS_IMETHODIMP
nsDocShell52::GetAllowAuth(bool *aAllowAuth) {
  return mDocShell->GetAllowAuth(aAllowAuth);
}

NS_IMETHODIMP
nsDocShell52::SetAllowAuth(bool aAllowAuth) {
  return mDocShell->SetAllowAuth(aAllowAuth);
}

NS_IMETHODIMP
nsDocShell52::GetZoom(float *aZoom) {
  return mDocShell->GetZoom(aZoom);
}

NS_IMETHODIMP
nsDocShell52::SetZoom(float aZoom) {
  return mDocShell->SetZoom(aZoom);
}

NS_IMETHODIMP
nsDocShell52::GetLoadType(uint32_t *aLoadType) {
  return mDocShell->GetLoadType(aLoadType);
}

NS_IMETHODIMP
nsDocShell52::SetLoadType(uint32_t aLoadType) {
  return mDocShell->SetLoadType(aLoadType);
}

NS_IMETHODIMP
nsDocShell52::GetDefaultLoadFlags(nsLoadFlags *aDefaultLoadFlags) {
  return mDocShell->GetDefaultLoadFlags(aDefaultLoadFlags);
}

NS_IMETHODIMP
nsDocShell52::SetDefaultLoadFlags(nsLoadFlags aDefaultLoadFlags) {
  return mDocShell->SetDefaultLoadFlags(aDefaultLoadFlags);
}

NS_IMETHODIMP
nsDocShell52::IsBeingDestroyed(bool *_retval) {
  return mDocShell->IsBeingDestroyed(_retval);
}

NS_IMETHODIMP
nsDocShell52::GetIsExecutingOnLoadHandler(bool *aIsExecutingOnLoadHandler) {
  return mDocShell->GetIsExecutingOnLoadHandler(aIsExecutingOnLoadHandler);
}

NS_IMETHODIMP
nsDocShell52::GetLayoutHistoryState(nsILayoutHistoryState **aLayoutHistoryState) {
  return mDocShell->GetLayoutHistoryState(aLayoutHistoryState);
}

NS_IMETHODIMP
nsDocShell52::SetLayoutHistoryState(nsILayoutHistoryState *aLayoutHistoryState) {
  return mDocShell->SetLayoutHistoryState(aLayoutHistoryState);
}

NS_IMETHODIMP
nsDocShell52::SuspendRefreshURIs() {
  return mDocShell->SuspendRefreshURIs();
}

NS_IMETHODIMP
nsDocShell52::ResumeRefreshURIs() {
  return mDocShell->ResumeRefreshURIs();
}

NS_IMETHODIMP
nsDocShell52::GetRestoringDocument(bool *aRestoringDocument) {
  return mDocShell->GetRestoringDocument(aRestoringDocument);
}

NS_IMETHODIMP
nsDocShell52::GetUseErrorPages(bool *aUseErrorPages) {
  return mDocShell->GetUseErrorPages(aUseErrorPages);
}

NS_IMETHODIMP
nsDocShell52::SetUseErrorPages(bool aUseErrorPages) {
  return mDocShell->SetUseErrorPages(aUseErrorPages);
}

NS_IMETHODIMP
nsDocShell52::DisplayLoadError(nsresult aError, nsIURI *aURI, const char16_t * aURL, nsIChannel *aFailedChannel, bool *_retval) {
  return mDocShell->DisplayLoadError(aError, aURI, aURL, aFailedChannel, _retval);
}

NS_IMETHODIMP
nsDocShell52::GetFailedChannel(nsIChannel **aFailedChannel) {
  return mDocShell->GetFailedChannel(aFailedChannel);
}

NS_IMETHODIMP
nsDocShell52::HistoryPurged(int32_t numEntries) {
  return mDocShell->HistoryPurged(numEntries);
}

NS_IMETHODIMP
nsDocShell52::GetCurrentDocumentChannel(nsIChannel **aCurrentDocumentChannel) {
  return mDocShell->GetCurrentDocumentChannel(aCurrentDocumentChannel);
}

NS_IMETHODIMP
nsDocShell52::GetIsInUnload(bool *aIsInUnload) {
  return mDocShell->GetIsInUnload(aIsInUnload);
}

NS_IMETHODIMP_(void)
nsDocShell52::DetachEditorFromWindow() {
  return mDocShell->DetachEditorFromWindow();
}

NS_IMETHODIMP
nsDocShell52::GetCharset(nsACString& aCharset) {
  return mDocShell->GetCharset(aCharset);
}

NS_IMETHODIMP
nsDocShell52::Now(DOMHighResTimeStamp *_retval) {
  return mDocShell->Now(_retval);
}

NS_IMETHODIMP
nsDocShell52::AddWeakPrivacyTransitionObserver(nsIPrivacyTransitionObserver *obs) {
  return mDocShell->AddWeakPrivacyTransitionObserver(obs);
}

NS_IMETHODIMP
nsDocShell52::AddWeakReflowObserver(nsIReflowObserver *obs) {
  return mDocShell->AddWeakReflowObserver(obs);
}

NS_IMETHODIMP
nsDocShell52::RemoveWeakReflowObserver(nsIReflowObserver *obs) {
  return mDocShell->RemoveWeakReflowObserver(obs);
}

NS_IMETHODIMP
nsDocShell52::NotifyReflowObservers(bool interruptible, DOMHighResTimeStamp start, DOMHighResTimeStamp end) {
  return mDocShell->NotifyReflowObservers(interruptible, start, end);
}

NS_IMETHODIMP
nsDocShell52::AddWeakScrollObserver(nsIScrollObserver *obs) {
  return mDocShell->AddWeakScrollObserver(obs);
}

NS_IMETHODIMP
nsDocShell52::RemoveWeakScrollObserver(nsIScrollObserver *obs) {
  return mDocShell->RemoveWeakScrollObserver(obs);
}

NS_IMETHODIMP
nsDocShell52::NotifyScrollObservers() {
  return mDocShell->NotifyScrollObservers();
}

NS_IMETHODIMP
nsDocShell52::GetIsTopLevelContentDocShell(bool *aIsTopLevelContentDocShell) {
  return mDocShell->GetIsTopLevelContentDocShell(aIsTopLevelContentDocShell);
}

NS_IMETHODIMP
nsDocShell52::GetAsyncPanZoomEnabled(bool *aAsyncPanZoomEnabled) {
  return mDocShell->GetAsyncPanZoomEnabled(aAsyncPanZoomEnabled);
}

NS_IMETHODIMP
nsDocShell52::GetMayEnableCharacterEncodingMenu(bool *aMayEnableCharacterEncodingMenu) {
  return mDocShell->GetMayEnableCharacterEncodingMenu(aMayEnableCharacterEncodingMenu);
}

NS_IMETHODIMP
nsDocShell52::GetEditor(nsIEditor52** aEditor) {
  *aEditor = nullptr;
  nsCOMPtr<nsIEditor> editor;
  nsresult rv = mDocShell->GetEditor(getter_AddRefs(editor));
  NS_ENSURE_SUCCESS(rv, rv);
  return editor ? CallQueryInterface(editor, aEditor) : NS_OK;
}

NS_IMETHODIMP
nsDocShell52::SetEditor(nsIEditor52* aEditor) {
  nsCOMPtr<nsIEditor> editor = do_QueryInterface(aEditor);
  return mDocShell->SetEditor(editor);
}

NS_IMETHODIMP
nsDocShell52::GetEditable(bool *aEditable) {
  return mDocShell->GetEditable(aEditable);
}

NS_IMETHODIMP
nsDocShell52::GetHasEditingSession(bool *aHasEditingSession) {
  return mDocShell->GetHasEditingSession(aHasEditingSession);
}

NS_IMETHODIMP
nsDocShell52::MakeEditable(bool inWaitForUriLoad) {
  return mDocShell->MakeEditable(inWaitForUriLoad);
}

NS_IMETHODIMP
nsDocShell52::IsCommandEnabled(const char * command, bool *_retval) {
  return mDocShell->IsCommandEnabled(command, _retval);
}

NS_IMETHODIMP
nsDocShell52::DoCommand(const char * command) {
  return mDocShell->DoCommand(command);
}

NS_IMETHODIMP
nsDocShell52::DoCommandWithParams(const char * command, nsICommandParams *aParams) {
  return mDocShell->DoCommandWithParams(command, aParams);
}

NS_IMETHODIMP_(bool)
nsDocShell52::IsInvisible() {
  return mDocShell->IsInvisible();
}

NS_IMETHODIMP_(void)
nsDocShell52::SetInvisible(bool aIsInvisibleDochsell) {
  return mDocShell->SetInvisible(aIsInvisibleDochsell);
}

nsIScriptGlobalObject *
nsDocShell52::GetScriptGlobalObject() {
  return mDocShell->GetScriptGlobalObject();
}

NS_IMETHODIMP
nsDocShell52::GetHasLoadedNonBlankURI(bool *aHasLoadedNonBlankURI) {
  return mDocShell->GetHasLoadedNonBlankURI(aHasLoadedNonBlankURI);
}

NS_IMETHODIMP
nsDocShell52::GetWindowDraggingAllowed(bool *aWindowDraggingAllowed) {
  return mDocShell->GetWindowDraggingAllowed(aWindowDraggingAllowed);
}

NS_IMETHODIMP
nsDocShell52::SetWindowDraggingAllowed(bool aWindowDraggingAllowed) {
  return mDocShell->SetWindowDraggingAllowed(aWindowDraggingAllowed);
}

NS_IMETHODIMP
nsDocShell52::GetCurrentScrollRestorationIsManual(bool *aCurrentScrollRestorationIsManual) {
  return mDocShell->GetCurrentScrollRestorationIsManual(aCurrentScrollRestorationIsManual);
}

NS_IMETHODIMP
nsDocShell52::SetCurrentScrollRestorationIsManual(bool aCurrentScrollRestorationIsManual) {
  return mDocShell->SetCurrentScrollRestorationIsManual(aCurrentScrollRestorationIsManual);
}

NS_IMETHODIMP
nsDocShell52::GetOriginAttributes(JSContext* cx, JS::MutableHandle<JS::Value> _retval) {
  return mDocShell->GetOriginAttributes(cx, _retval);
}

NS_IMETHODIMP
nsDocShell52::SetOriginAttributes(JS::Handle<JS::Value> aAttrs, JSContext* cx) {
  return mDocShell->SetOriginAttributes(aAttrs, cx);
}

NS_IMETHODIMP
nsDocShell52::GetEditingSession(nsIEditingSession52 **aEditingSession) {
  *aEditingSession = nullptr;
  nsCOMPtr<nsIEditingSession> editingSession;
  nsresult rv = mDocShell->GetEditingSession(getter_AddRefs(editingSession));
  NS_ENSURE_SUCCESS(rv, rv);
  return editingSession ? CallQueryInterface(editingSession, aEditingSession)
                        : NS_OK;
}

NS_IMETHODIMP
nsDocShell52::GetName(nsAString& aName) {
  return mDocShell->GetName(aName);
}

NS_IMETHODIMP
nsDocShell52::SetName(const nsAString& aName) {
  return mDocShell->SetName(aName);
}

NS_IMETHODIMP
nsDocShell52::NameEquals(const nsAString& name, bool *_retval) {
  return mDocShell->NameEquals(name, _retval);
}

NS_IMETHODIMP
nsDocShell52::GetItemType(int32_t *aItemType) {
  return mDocShell->GetItemType(aItemType);
}

int32_t
nsDocShell52::ItemType() {
  return mDocShell->ItemType();
}

mozilla::dom::Document *
nsDocShell52::GetDocument() {
  return mDocShell->GetDocument();
}

nsPIDOMWindowOuter *
nsDocShell52::GetWindow() {
  return mDocShell->GetWindow();
}

NS_IMETHODIMP
nsDocShell52::CancelRefreshURITimers() {
  return mDocShell->CancelRefreshURITimers();
}

NS_IMETHODIMP
nsDocShell52::GetRefreshPending(bool *aRefreshPending) {
  return mDocShell->GetRefreshPending(aRefreshPending);
}

//*****************************************************************************
// nsDocShell52: 52 nsIDocShell members without a 153 counterpart
//*****************************************************************************

NS_IMETHODIMP
nsDocShell52::LoadURI(nsIURI* aURI, nsIDocShellLoadInfo* aLoadInfo,
                      uint32_t aLoadFlags, bool aFirstParty) {
  // 52's load info carried the referrer, owner and post data; 153 has no
  // scriptable load info, so the load is made as a chrome-initiated one.
  NS_ENSURE_ARG(aURI);
  LoadURIOptions options;
  options.mTriggeringPrincipal = nsContentUtils::GetSystemPrincipal();
  // 52 had no top-level data: blocking.
  options.mLoadFlags = (aLoadFlags & ~kLoadFlagsAllowMixedContent52) |
                       nsIWebNavigation153::LOAD_FLAGS_FORCE_ALLOW_DATA_URI;
  return mDocShell->LoadURI(aURI, options);
}

NS_IMETHODIMP
nsDocShell52::LoadStream(nsIInputStream* aStream, nsIURI* aURI,
                         const nsACString& aContentType,
                         const nsACString& aContentCharset,
                         nsIDocShellLoadInfo* aLoadInfo) {
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP
nsDocShell52::InternalLoad(
    nsIURI* aURI, nsIURI* aOriginalURI, bool aLoadReplace, nsIURI* aReferrer,
    uint32_t aReferrerPolicy, nsIPrincipal52* aTriggeringPrincipal,
    nsIPrincipal52* aPrincipalToInherit, uint32_t aFlags,
    const nsAString& aWindowTarget, const char* aTypeHint,
    const nsAString& aFileName, nsIInputStream* aPostDataStream,
    nsIInputStream* aHeadersStream, uint32_t aLoadFlags, nsISHEntry* aSHEntry,
    bool aFirstParty, const nsAString& aSrcdoc, nsIDocShell* aSourceDocShell,
    nsIURI* aBaseURI, nsIDocShell** aDocShell, nsIRequest** aRequest) {
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP
nsDocShell52::CreateLoadInfo(nsIDocShellLoadInfo** aLoadInfo) {
  NS_ENSURE_ARG_POINTER(aLoadInfo);
  *aLoadInfo = nullptr;
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP
nsDocShell52::SetCurrentURI(nsIURI* aURI) {
  NS_ENSURE_ARG(aURI);
  // 52 fired onLocationChange for the new URI.
  mDocShell->SetCurrentURI(aURI, nullptr, true, false, 0);
  return NS_OK;
}

NS_IMETHODIMP
nsDocShell52::FirePageHideNotification(bool aIsUnload) {
  return mDocShell->FirePageHideNotification();
}

NS_IMETHODIMP
nsDocShell52::GetPresContext(nsPresContext** aPresContext) {
  NS_ENSURE_ARG_POINTER(aPresContext);
  RefPtr<nsPresContext> presContext = mDocShell->GetPresContext();
  presContext.forget(aPresContext);
  return NS_OK;
}

NS_IMETHODIMP_(mozilla::PresShell*)
nsDocShell52::GetPresShell() { return mDocShell->GetPresShell(); }

NS_IMETHODIMP
nsDocShell52::GetEldestPresShell(mozilla::PresShell** aEldestPresShell) {
  NS_ENSURE_ARG_POINTER(aEldestPresShell);
  RefPtr<PresShell> presShell = mDocShell->GetEldestPresShell();
  presShell.forget(aEldestPresShell);
  return NS_OK;
}

NS_IMETHODIMP
nsDocShell52::GetContentViewer(nsIContentViewer** aContentViewer) {
  NS_ENSURE_ARG_POINTER(aContentViewer);
  *aContentViewer = nullptr;
  nsCOMPtr<nsIDocumentViewer> viewer;
  mDocShell->GetDocViewer(getter_AddRefs(viewer));
  if (!viewer) {
    return NS_OK;
  }
  return CallQueryInterface(viewer, aContentViewer);
}

NS_IMETHODIMP
nsDocShell52::GetChromeEventHandler(nsIDOMEventTarget** aChromeEventHandler) {
  NS_ENSURE_ARG_POINTER(aChromeEventHandler);
  *aChromeEventHandler = nullptr;
  RefPtr<EventTarget> handler;
  mDocShell->GetChromeEventHandler(getter_AddRefs(handler));
  if (!handler) {
    return NS_OK;
  }
  return CallQueryInterface(handler, aChromeEventHandler);
}

NS_IMETHODIMP
nsDocShell52::SetChromeEventHandler(nsIDOMEventTarget* aChromeEventHandler) {
  nsCOMPtr<EventTarget> handler = do_QueryInterface(aChromeEventHandler);
  if (aChromeEventHandler && !handler) {
    return NS_ERROR_INVALID_ARG;
  }
  return mDocShell->SetChromeEventHandler(handler);
}

NS_IMETHODIMP
nsDocShell52::GetAllowPlugins(bool* aAllowPlugins) {
  NS_ENSURE_ARG_POINTER(aAllowPlugins);
  *aAllowPlugins = mDocShell->mAllowPlugins52;
  return NS_OK;
}

NS_IMETHODIMP
nsDocShell52::SetAllowPlugins(bool aAllowPlugins) {
  mDocShell->mAllowPlugins52 = aAllowPlugins;
  return NS_OK;
}

NS_IMETHODIMP
nsDocShell52::GetAllowJavascript(bool* aAllowJavascript) {
  NS_ENSURE_ARG_POINTER(aAllowJavascript);
  *aAllowJavascript = mDocShell->mBrowsingContext->GetAllowJavascript();
  return NS_OK;
}

NS_IMETHODIMP
nsDocShell52::SetAllowJavascript(bool aAllowJavascript) {
  // The browsing context's flag can only be changed in the parent process.
  if (!XRE_IsParentProcess()) {
    return NS_ERROR_NOT_AVAILABLE;
  }
  return mDocShell->mBrowsingContext->SetAllowJavascript(aAllowJavascript);
}

NS_IMETHODIMP
nsDocShell52::GetInheritPrivateBrowsingId(bool* aInheritPrivateBrowsingId) {
  NS_ENSURE_ARG_POINTER(aInheritPrivateBrowsingId);
  *aInheritPrivateBrowsingId = mDocShell->mInheritPrivateBrowsingId52;
  return NS_OK;
}

NS_IMETHODIMP
nsDocShell52::SetInheritPrivateBrowsingId(bool aInheritPrivateBrowsingId) {
  mDocShell->mInheritPrivateBrowsingId52 = aInheritPrivateBrowsingId;
  return NS_OK;
}

NS_IMETHODIMP
nsDocShell52::GetDocShellEnumerator(int32_t aItemType, int32_t aDirection,
                                    nsISimpleEnumerator** aResult) {
  NS_ENSURE_ARG_POINTER(aResult);
  nsTArray<RefPtr<nsIDocShell153>> docShells;
  nsresult rv = mDocShell->GetAllDocShellsInSubtree(
      aItemType,
      aDirection == nsIDocShell::ENUMERATE_BACKWARDS
          ? nsIDocShell153::ENUMERATE_BACKWARDS
          : nsIDocShell153::ENUMERATE_FORWARDS,
      docShells);
  NS_ENSURE_SUCCESS(rv, rv);
  nsCOMArray<nsIDocShell> docShells52;
  for (const auto& docShell : docShells) {
    nsCOMPtr<nsIDocShell> docShell52 = do_QueryInterface(docShell);
    if (docShell52) {
      docShells52.AppendObject(docShell52);
    }
  }
  return NS_NewArrayEnumerator(aResult, docShells52, NS_GET_IID(nsIDocShell));
}

NS_IMETHODIMP
nsDocShell52::GetAppType(uint32_t* aAppType) {
  NS_ENSURE_ARG_POINTER(aAppType);
  nsIDocShell153::AppType appType;
  nsresult rv = mDocShell->GetAppType(&appType);
  *aAppType = appType;
  return rv;
}

NS_IMETHODIMP
nsDocShell52::SetAppType(uint32_t aAppType) {
  if (aAppType > nsIDocShell::APP_TYPE_EDITOR) {
    return NS_ERROR_INVALID_ARG;
  }
  return mDocShell->SetAppType(nsIDocShell153::AppType(aAppType));
}

NS_IMETHODIMP
nsDocShell52::GetMarginWidth(int32_t* aMarginWidth) {
  NS_ENSURE_ARG_POINTER(aMarginWidth);
  *aMarginWidth = mDocShell->GetFrameMargins().width;
  return NS_OK;
}

NS_IMETHODIMP
nsDocShell52::SetMarginWidth(int32_t aMarginWidth) {
  CSSIntSize margins = mDocShell->GetFrameMargins();
  margins.width = aMarginWidth;
  mDocShell->UpdateFrameMargins(margins);
  return NS_OK;
}

NS_IMETHODIMP
nsDocShell52::GetMarginHeight(int32_t* aMarginHeight) {
  NS_ENSURE_ARG_POINTER(aMarginHeight);
  *aMarginHeight = mDocShell->GetFrameMargins().height;
  return NS_OK;
}

NS_IMETHODIMP
nsDocShell52::SetMarginHeight(int32_t aMarginHeight) {
  CSSIntSize margins = mDocShell->GetFrameMargins();
  margins.height = aMarginHeight;
  mDocShell->UpdateFrameMargins(margins);
  return NS_OK;
}

NS_IMETHODIMP
nsDocShell52::TabToTreeOwner(bool aForward, bool aForDocumentNavigation,
                             bool* aTookFocus) {
  // 52 asked the tree owner's nsIWebBrowserChromeFocus, which 153 removed;
  // focus stays in the document, as 52 did without that interface.
  NS_ENSURE_ARG_POINTER(aTookFocus);
  *aTookFocus = false;
  return NS_OK;
}

NS_IMETHODIMP
nsDocShell52::GetBusyFlags(uint32_t* aBusyFlags) {
  NS_ENSURE_ARG_POINTER(aBusyFlags);
  nsIDocShell153::BusyFlags busyFlags;
  nsresult rv = mDocShell->GetBusyFlags(&busyFlags);
  *aBusyFlags = busyFlags;
  return rv;
}

NS_IMETHODIMP
nsDocShell52::GetShouldSaveLayoutState(bool* aShouldSaveLayoutState) {
  NS_ENSURE_ARG_POINTER(aShouldSaveLayoutState);
  // 52 answered the current session history entry's flag, which defaults to
  // true; 153 keeps it inside the entry without a getter.
  *aShouldSaveLayoutState = !!mDocShell->mActiveEntry;
  return NS_OK;
}

NS_IMETHODIMP
nsDocShell52::GetSecurityUI(nsISecureBrowserUI** aSecurityUI) {
  NS_ENSURE_ARG_POINTER(aSecurityUI);
  nsCOMPtr<nsISecureBrowserUI> securityUI = mDocShell->mSecurityUI52;
  if (!securityUI && XRE_IsParentProcess() &&
      mDocShell->mBrowsingContext->IsTop()) {
    securityUI =
        mDocShell->mBrowsingContext->Canonical()->GetSecureBrowserUI();
  }
  securityUI.forget(aSecurityUI);
  return NS_OK;
}

NS_IMETHODIMP
nsDocShell52::SetSecurityUI(nsISecureBrowserUI* aSecurityUI) {
  mDocShell->mSecurityUI52 = aSecurityUI;
  return NS_OK;
}

NS_IMETHODIMP
nsDocShell52::BeginRestore(nsIContentViewer* aViewer, bool aTop) {
  // Documents come back from the back-forward cache in the parent's session
  // history in 153; there is no per-docshell restore to begin.
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP
nsDocShell52::FinishRestore() { return NS_OK; }

NS_IMETHODIMP
nsDocShell52::GetPreviousTransIndex(int32_t* aPreviousTransIndex) {
  return mDocShell->GetPreviousEntryIndex(aPreviousTransIndex);
}

NS_IMETHODIMP
nsDocShell52::GetLoadedTransIndex(int32_t* aLoadedTransIndex) {
  return mDocShell->GetLoadedEntryIndex(aLoadedTransIndex);
}

NS_IMETHODIMP
nsDocShell52::GetSessionStorageForPrincipal(nsIPrincipal52* aPrincipal,
                                            const nsAString& aDocumentURI,
                                            bool aCreate,
                                            nsIDOMStorage** aStorage) {
  NS_ENSURE_ARG_POINTER(aStorage);
  *aStorage = nullptr;
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP
nsDocShell52::AddSessionStorage(nsIPrincipal52* aPrincipal,
                                nsIDOMStorage* aStorage) {
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP
nsDocShell52::SetChildOffset(uint32_t aOffset) { return NS_OK; }

NS_IMETHODIMP
nsDocShell52::GetChannelIsUnsafe(bool* aChannelIsUnsafe) {
  NS_ENSURE_ARG_POINTER(aChannelIsUnsafe);
  *aChannelIsUnsafe = false;
  return NS_OK;
}

// The security state of the top window, as 52 read it from the root docshell.
// Only the parent process holds it.
static WindowGlobalParent* TopWindowGlobal52(BrowsingContext* aContext) {
  if (!XRE_IsParentProcess() || !aContext) {
    return nullptr;
  }
  return aContext->Top()->Canonical()->GetCurrentWindowGlobal();
}

static bool HasSecurityFlag52(BrowsingContext* aContext, uint32_t aFlag) {
  RefPtr<WindowGlobalParent> wgp = TopWindowGlobal52(aContext);
  return wgp && (wgp->GetSecurityFlags() & aFlag);
}

static bool HasContentBlockingFlag52(BrowsingContext* aContext,
                                     uint32_t aFlag) {
  RefPtr<WindowGlobalParent> wgp = TopWindowGlobal52(aContext);
  return wgp && wgp->GetContentBlockingLog()->HasBlockedAnyOfType(aFlag);
}

NS_IMETHODIMP
nsDocShell52::GetHasMixedActiveContentLoaded(bool* aResult) {
  NS_ENSURE_ARG_POINTER(aResult);
  *aResult = HasSecurityFlag52(
      mDocShell->mBrowsingContext,
      nsIWebProgressListener::STATE_LOADED_MIXED_ACTIVE_CONTENT);
  return NS_OK;
}

NS_IMETHODIMP
nsDocShell52::GetHasMixedActiveContentBlocked(bool* aResult) {
  NS_ENSURE_ARG_POINTER(aResult);
  *aResult = HasSecurityFlag52(
      mDocShell->mBrowsingContext,
      nsIWebProgressListener::STATE_BLOCKED_MIXED_ACTIVE_CONTENT);
  return NS_OK;
}

NS_IMETHODIMP
nsDocShell52::GetHasMixedDisplayContentLoaded(bool* aResult) {
  NS_ENSURE_ARG_POINTER(aResult);
  *aResult = HasSecurityFlag52(
      mDocShell->mBrowsingContext,
      nsIWebProgressListener::STATE_LOADED_MIXED_DISPLAY_CONTENT);
  return NS_OK;
}

NS_IMETHODIMP
nsDocShell52::GetHasMixedDisplayContentBlocked(bool* aResult) {
  NS_ENSURE_ARG_POINTER(aResult);
  *aResult = HasSecurityFlag52(
      mDocShell->mBrowsingContext,
      nsIWebProgressListener::STATE_BLOCKED_MIXED_DISPLAY_CONTENT);
  return NS_OK;
}

NS_IMETHODIMP
nsDocShell52::GetHasTrackingContentBlocked(bool* aResult) {
  NS_ENSURE_ARG_POINTER(aResult);
  *aResult = HasContentBlockingFlag52(
      mDocShell->mBrowsingContext,
      nsIWebProgressListener::STATE_BLOCKED_TRACKING_CONTENT);
  return NS_OK;
}

NS_IMETHODIMP
nsDocShell52::GetHasTrackingContentLoaded(bool* aResult) {
  NS_ENSURE_ARG_POINTER(aResult);
  *aResult = HasContentBlockingFlag52(
      mDocShell->mBrowsingContext,
      nsIWebProgressListener::STATE_LOADED_TRACKING_CONTENT);
  return NS_OK;
}

NS_IMETHODIMP
nsDocShell52::GetIsOffScreenBrowser(bool* aIsOffScreenBrowser) {
  NS_ENSURE_ARG_POINTER(aIsOffScreenBrowser);
  *aIsOffScreenBrowser = mDocShell->mIsOffScreenBrowser52;
  return NS_OK;
}

NS_IMETHODIMP
nsDocShell52::SetIsOffScreenBrowser(bool aIsOffScreenBrowser) {
  mDocShell->mIsOffScreenBrowser52 = aIsOffScreenBrowser;
  return NS_OK;
}

NS_IMETHODIMP
nsDocShell52::GetPrintPreview(nsIWebBrowserPrint52** aPrintPreview) {
  NS_ENSURE_ARG_POINTER(aPrintPreview);
  *aPrintPreview = nullptr;
#ifdef NS_PRINTING
  nsCOMPtr<nsIDocumentViewer> viewer;
  mDocShell->GetDocViewer(getter_AddRefs(viewer));
  nsCOMPtr<nsIWebBrowserPrint52> print = do_QueryInterface(viewer);
  print.forget(aPrintPreview);
  return NS_OK;
#else
  return NS_ERROR_NOT_IMPLEMENTED;
#endif
}

NS_IMETHODIMP
nsDocShell52::GetCanExecuteScripts(bool* aCanExecuteScripts) {
  NS_ENSURE_ARG_POINTER(aCanExecuteScripts);
  *aCanExecuteScripts = mDocShell->mBrowsingContext->CanExecuteScripts();
  return NS_OK;
}

NS_IMETHODIMP
nsDocShell52::GetIsActive(bool* aIsActive) {
  NS_ENSURE_ARG_POINTER(aIsActive);
  *aIsActive = mDocShell->mBrowsingContext->IsActive();
  return NS_OK;
}

NS_IMETHODIMP
nsDocShell52::SetIsActive(bool aIsActive) {
  // 153 keeps activeness on the top browsing context, set by the parent; it
  // propagates to every frame as 52's setter did.
  BrowsingContext* bc = mDocShell->mBrowsingContext;
  if (!XRE_IsParentProcess() || !bc->IsTop()) {
    return NS_OK;
  }
  ErrorResult rv;
  bc->Canonical()->SetIsActive(aIsActive, rv);
  return rv.StealNSResult();
}

NS_IMETHODIMP
nsDocShell52::SetIsPrerendered() { return NS_OK; }

NS_IMETHODIMP
nsDocShell52::GetIsPrerendered(bool* aIsPrerendered) {
  NS_ENSURE_ARG_POINTER(aIsPrerendered);
  *aIsPrerendered = false;
  return NS_OK;
}

NS_IMETHODIMP
nsDocShell52::GetHistoryID(uint64_t* aHistoryID) {
  NS_ENSURE_ARG_POINTER(aHistoryID);
  *aHistoryID = DocShellHistoryID52(mDocShell->HistoryID());
  return NS_OK;
}

NS_IMETHODIMP
nsDocShell52::GetIsAppTab(bool* aIsAppTab) {
  NS_ENSURE_ARG_POINTER(aIsAppTab);
  *aIsAppTab = mDocShell->mBrowsingContext->Top()->GetIsAppTab();
  return NS_OK;
}

NS_IMETHODIMP
nsDocShell52::SetIsAppTab(bool aIsAppTab) {
  BrowsingContext* bc = mDocShell->mBrowsingContext;
  if (!XRE_IsParentProcess() || !bc->IsTop()) {
    return NS_ERROR_NOT_AVAILABLE;
  }
  return bc->SetIsAppTab(aIsAppTab);
}

NS_IMETHODIMP
nsDocShell52::CreateAboutBlankContentViewer(nsIPrincipal52* aPrincipal) {
  nsCOMPtr<nsIPrincipal> principal = do_QueryInterface(aPrincipal);
  return mDocShell->CreateAboutBlankDocumentViewer(principal, principal,
                                                   nullptr);
}

NS_IMETHODIMP
nsDocShell52::SetCharset(const nsACString& aCharset) {
  // 52's charset setter set the forced charset.
  return SetForcedCharset(aCharset);
}

NS_IMETHODIMP
nsDocShell52::GatherCharsetMenuTelemetry() { return NS_OK; }

NS_IMETHODIMP
nsDocShell52::GetForcedCharset(nsACString& aForcedCharset) {
  aForcedCharset = mDocShell->mForcedCharset52;
  return NS_OK;
}

NS_IMETHODIMP
nsDocShell52::SetForcedCharset(const nsACString& aForcedCharset) {
  if (aForcedCharset.IsEmpty()) {
    mDocShell->mForcedCharset52.Truncate();
    return NS_OK;
  }
  const Encoding* encoding = Encoding::ForLabel(aForcedCharset);
  if (!encoding || !encoding->IsAsciiCompatible()) {
    return NS_ERROR_INVALID_ARG;
  }
  encoding->Name(mDocShell->mForcedCharset52);
  return NS_OK;
}

void nsDocShell52::SetParentCharset(const nsACString& aParentCharset,
                                    int32_t aParentCharsetSource,
                                    nsIPrincipal52* aParentCharsetPrincipal) {
  const Encoding* encoding = Encoding::ForLabel(aParentCharset);
  nsCOMPtr<nsIPrincipal> principal = do_QueryInterface(aParentCharsetPrincipal);
  mDocShell->SetParentCharset(encoding, aParentCharsetSource, principal);
}

void nsDocShell52::GetParentCharset(nsACString& aParentCharset,
                                    int32_t* aParentCharsetSource,
                                    nsIPrincipal52** aParentCharsetPrincipal) {
  const Encoding* encoding = nullptr;
  nsCOMPtr<nsIPrincipal> principal;
  mDocShell->GetParentCharset(encoding, aParentCharsetSource,
                              getter_AddRefs(principal));
  nsCOMPtr<nsIPrincipal52> principal52 = do_QueryInterface(principal);
  principal52.forget(aParentCharsetPrincipal);
  if (encoding) {
    encoding->Name(aParentCharset);
  } else {
    aParentCharset.Truncate();
  }
}

NS_IMETHODIMP
nsDocShell52::GetRecordProfileTimelineMarkers(bool* aRecord) {
  NS_ENSURE_ARG_POINTER(aRecord);
  *aRecord = mDocShell->mRecordProfileTimelineMarkers52;
  return NS_OK;
}

NS_IMETHODIMP
nsDocShell52::SetRecordProfileTimelineMarkers(bool aRecord) {
  mDocShell->mRecordProfileTimelineMarkers52 = aRecord;
  return NS_OK;
}

NS_IMETHODIMP
nsDocShell52::PopProfileTimelineMarkers(JSContext* aCx,
                                        JS::MutableHandle<JS::Value> aOut) {
  // 153 removed docshell timeline markers; nothing is ever recorded.
  JS::Rooted<JSObject*> array(aCx, JS::NewArrayObject(aCx, 0));
  if (!array) {
    return NS_ERROR_OUT_OF_MEMORY;
  }
  aOut.setObject(*array);
  return NS_OK;
}

NS_IMETHODIMP
nsDocShell52::GetIsApp(bool* aIsApp) {
  NS_ENSURE_ARG_POINTER(aIsApp);
  *aIsApp = false;
  return NS_OK;
}

NS_IMETHODIMP
nsDocShell52::GetFrameType(uint32_t* aFrameType) {
  NS_ENSURE_ARG_POINTER(aFrameType);
  *aFrameType = mDocShell->mFrameType52;
  return NS_OK;
}

NS_IMETHODIMP
nsDocShell52::SetFrameType(uint32_t aFrameType) {
  mDocShell->mFrameType52 = aFrameType;
  return NS_OK;
}

NS_IMETHODIMP
nsDocShell52::GetIsMozBrowserOrApp(bool* aResult) {
  NS_ENSURE_ARG_POINTER(aResult);
  *aResult = mDocShell->mFrameType52 != nsIDocShell::FRAME_TYPE_REGULAR;
  return NS_OK;
}

NS_IMETHODIMP
nsDocShell52::GetIsIsolatedMozBrowserElement(bool* aResult) {
  NS_ENSURE_ARG_POINTER(aResult);
  *aResult = false;
  return NS_OK;
}

NS_IMETHODIMP
nsDocShell52::GetIsInIsolatedMozBrowserElement(bool* aResult) {
  NS_ENSURE_ARG_POINTER(aResult);
  *aResult = false;
  return NS_OK;
}

NS_IMETHODIMP
nsDocShell52::GetIsInMozBrowserOrApp(bool* aResult) {
  NS_ENSURE_ARG_POINTER(aResult);
  *aResult = false;
  for (BrowsingContext* bc = mDocShell->mBrowsingContext; bc;
       bc = bc->GetParent()) {
    nsDocShell* docShell = nsDocShell::Cast(bc->GetDocShell());
    if (docShell &&
        docShell->mFrameType52 != nsIDocShell::FRAME_TYPE_REGULAR) {
      *aResult = true;
      break;
    }
  }
  return NS_OK;
}

NS_IMETHODIMP
nsDocShell52::GetAppId(uint32_t* aAppId) {
  NS_ENSURE_ARG_POINTER(aAppId);
  *aAppId = kNoAppId52;
  return NS_OK;
}

NS_IMETHODIMP
nsDocShell52::GetAppManifestURL(nsAString& aAppManifestURL) {
  aAppManifestURL.Truncate();
  return NS_OK;
}

NS_IMETHODIMP
nsDocShell52::GetSameTypeParentIgnoreBrowserAndAppBoundaries(
    nsIDocShell** aParent) {
  NS_ENSURE_ARG_POINTER(aParent);
  *aParent = nullptr;
  nsCOMPtr<nsIDocShellTreeItem153> parent;
  mDocShell->GetInProcessSameTypeParent(getter_AddRefs(parent));
  nsCOMPtr<nsIDocShell> parent52 = do_QueryInterface(parent);
  parent52.forget(aParent);
  return NS_OK;
}

NS_IMETHODIMP
nsDocShell52::GetSameTypeRootTreeItemIgnoreBrowserAndAppBoundaries(
    nsIDocShell** aRoot) {
  NS_ENSURE_ARG_POINTER(aRoot);
  *aRoot = nullptr;
  nsCOMPtr<nsIDocShellTreeItem153> root;
  mDocShell->GetInProcessSameTypeRootTreeItem(getter_AddRefs(root));
  nsCOMPtr<nsIDocShell> root52 = do_QueryInterface(root);
  root52.forget(aRoot);
  return NS_OK;
}

NS_IMETHODIMP
nsDocShell52::GetSandboxFlags(uint32_t* aSandboxFlags) {
  NS_ENSURE_ARG_POINTER(aSandboxFlags);
  *aSandboxFlags = mDocShell->mBrowsingContext->GetSandboxFlags();
  return NS_OK;
}

NS_IMETHODIMP
nsDocShell52::SetSandboxFlags(uint32_t aSandboxFlags) {
  return mDocShell->mBrowsingContext->SetSandboxFlags(aSandboxFlags);
}

NS_IMETHODIMP
nsDocShell52::GetOnePermittedSandboxedNavigator(nsIDocShell** aNavigator) {
  NS_ENSURE_ARG_POINTER(aNavigator);
  *aNavigator = nullptr;
  RefPtr<BrowsingContext> navigator =
      mDocShell->mBrowsingContext->GetOnePermittedSandboxedNavigator();
  if (navigator) {
    nsCOMPtr<nsIDocShell> docShell = do_QueryInterface(navigator->GetDocShell());
    docShell.forget(aNavigator);
  }
  return NS_OK;
}

NS_IMETHODIMP
nsDocShell52::SetOnePermittedSandboxedNavigator(nsIDocShell* aNavigator) {
  nsCOMPtr<nsIDocShell153> navigator = do_QueryInterface(aNavigator);
  if (aNavigator && !navigator) {
    return NS_ERROR_INVALID_ARG;
  }
  RefPtr<BrowsingContext> bc =
      navigator ? navigator->GetBrowsingContext() : nullptr;
  return mDocShell->mBrowsingContext->SetOnePermittedSandboxedNavigator(bc);
}

bool nsDocShell52::IsSandboxedFrom(nsIDocShell* aTargetDocShell) {
  nsCOMPtr<nsIDocShell153> target = do_QueryInterface(aTargetDocShell);
  if (!target) {
    return false;
  }
  RefPtr<BrowsingContext> targetBC = target->GetBrowsingContext();
  return mDocShell->mBrowsingContext->IsSandboxedFrom(targetBC);
}

NS_IMETHODIMP
nsDocShell52::GetMixedContentChannel(nsIChannel** aMixedContentChannel) {
  NS_ENSURE_ARG_POINTER(aMixedContentChannel);
  NS_IF_ADDREF(*aMixedContentChannel = mDocShell->mMixedContentChannel52);
  return NS_OK;
}

NS_IMETHODIMP
nsDocShell52::SetMixedContentChannel(nsIChannel* aMixedContentChannel) {
  mDocShell->mMixedContentChannel52 = aMixedContentChannel;
  return NS_OK;
}

NS_IMETHODIMP
nsDocShell52::GetAllowMixedContentAndConnectionData(
    bool* aRootHasSecureConnection, bool* aAllowMixedContent,
    bool* aIsRootDocShell) {
  NS_ENSURE_ARG_POINTER(aRootHasSecureConnection);
  NS_ENSURE_ARG_POINTER(aAllowMixedContent);
  NS_ENSURE_ARG_POINTER(aIsRootDocShell);
  *aRootHasSecureConnection = true;
  *aAllowMixedContent = false;
  *aIsRootDocShell = false;

  nsCOMPtr<nsIDocShellTreeItem153> sameTypeRoot;
  mDocShell->GetInProcessSameTypeRootTreeItem(getter_AddRefs(sameTypeRoot));
  NS_ASSERTION(sameTypeRoot,
               "No document shell root tree item from document shell tree "
               "item!");
  *aIsRootDocShell =
      sameTypeRoot.get() == static_cast<nsIDocShellTreeItem153*>(mDocShell);

  // As 52: the root's document principal decides whether the connection is
  // secure, and a load allows mixed content when its root's mixed content
  // channel is the root's current document channel.
  RefPtr<Document> rootDoc = sameTypeRoot ? sameTypeRoot->GetDocument() : nullptr;
  if (rootDoc) {
    nsCOMPtr<nsIPrincipal> rootPrincipal = rootDoc->NodePrincipal();
    *aRootHasSecureConnection =
        rootPrincipal->SchemeIs("https") || rootPrincipal->IsSystemPrincipal();

    nsDocShell* rootDocShell = nsDocShell::Cast(
        static_cast<nsIDocShell153*>(
            nsCOMPtr<nsIDocShell153>(do_QueryInterface(sameTypeRoot)).get()));
    if (rootDocShell && rootDocShell->mMixedContentChannel52) {
      nsCOMPtr<nsIChannel> rootChannel = rootDoc->GetChannel();
      *aAllowMixedContent =
          rootChannel && rootChannel == rootDocShell->mMixedContentChannel52;
    }
  }
  return NS_OK;
}

NS_IMETHODIMP_(bool)
nsDocShell52::PluginsAllowedInCurrentDoc() { return false; }

NS_IMETHODIMP
nsDocShell52::GetFullscreenAllowed(bool* aFullscreenAllowed) {
  NS_ENSURE_ARG_POINTER(aFullscreenAllowed);
  *aFullscreenAllowed = mDocShell->mBrowsingContext->FullscreenAllowed();
  return NS_OK;
}

NS_IMETHODIMP
nsDocShell52::SetFullscreenAllowed(bool aAllowed) {
  return mDocShell->mBrowsingContext->SetFullscreenAllowedByOwner(aAllowed);
}

NS_IMETHODIMP_(uint32_t)
nsDocShell52::OrientationLock() {
  return uint32_t(mDocShell->mBrowsingContext->Top()->GetOrientationLock());
}

NS_IMETHODIMP_(void)
nsDocShell52::SetOrientationLock(uint32_t aOrientationLock) {
  (void)mDocShell->mBrowsingContext->Top()->SetOrientationLock(
      hal::ScreenOrientation(aOrientationLock));
}

NS_IMETHODIMP
nsDocShell52::GetAffectPrivateSessionLifetime(bool* aAffect) {
  NS_ENSURE_ARG_POINTER(aAffect);
  *aAffect = mDocShell->mAffectPrivateSessionLifetime52;
  return NS_OK;
}

NS_IMETHODIMP
nsDocShell52::SetAffectPrivateSessionLifetime(bool aAffect) {
  mDocShell->mAffectPrivateSessionLifetime52 = aAffect;
  return NS_OK;
}

NS_IMETHODIMP
nsDocShell52::GetChildSHEntry(int32_t aChildOffset, nsISHEntry** aResult) {
  // Session history entries live in the parent's session history in 153;
  // docshells hold no entries to hand out.
  NS_ENSURE_ARG_POINTER(aResult);
  *aResult = nullptr;
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP
nsDocShell52::AddChildSHEntry(nsISHEntry* aCloneReference,
                              nsISHEntry* aHistoryEntry, int32_t aChildOffset,
                              uint32_t aLoadType, bool aCloneChildren) {
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP
nsDocShell52::GetUseGlobalHistory(bool* aUseGlobalHistory) {
  NS_ENSURE_ARG_POINTER(aUseGlobalHistory);
  *aUseGlobalHistory = mDocShell->mBrowsingContext->GetUseGlobalHistory();
  return NS_OK;
}

NS_IMETHODIMP
nsDocShell52::SetUseGlobalHistory(bool aUseGlobalHistory) {
  return mDocShell->mBrowsingContext->SetUseGlobalHistory(aUseGlobalHistory);
}

NS_IMETHODIMP
nsDocShell52::RemoveFromSessionHistory() { return NS_ERROR_NOT_IMPLEMENTED; }

NS_IMETHODIMP
nsDocShell52::GetCreatedDynamically(bool* aCreatedDynamically) {
  NS_ENSURE_ARG_POINTER(aCreatedDynamically);
  *aCreatedDynamically = mDocShell->GetCreatedDynamically();
  return NS_OK;
}

NS_IMETHODIMP
nsDocShell52::SetCreatedDynamically(bool aCreatedDynamically) {
  // The browsing context records this when its frame element creates it.
  return aCreatedDynamically == mDocShell->GetCreatedDynamically()
             ? NS_OK
             : NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP
nsDocShell52::GetCurrentSHEntry(nsISHEntry** aEntry, bool* aIsLoading) {
  NS_ENSURE_ARG_POINTER(aEntry);
  NS_ENSURE_ARG_POINTER(aIsLoading);
  *aEntry = nullptr;
  *aIsLoading = false;
  // The parent's session history holds the entries; content processes have
  // none to return.
  if (!XRE_IsParentProcess()) {
    return NS_OK;
  }
  RefPtr<SessionHistoryEntry> entry =
      mDocShell->mBrowsingContext->Canonical()->GetActiveSessionHistoryEntry();
  if (entry) {
    nsCOMPtr<nsISHEntry> entry52 =
        do_QueryInterface(static_cast<nsISHEntry153*>(entry));
    entry52.forget(aEntry);
  }
  return NS_OK;
}

NS_IMETHODIMP
nsDocShell52::GetDeviceSizeIsPageSize(bool* aDeviceSizeIsPageSize) {
  NS_ENSURE_ARG_POINTER(aDeviceSizeIsPageSize);
  *aDeviceSizeIsPageSize = mDocShell->mBrowsingContext->Top()->InRDMPane();
  return NS_OK;
}

NS_IMETHODIMP
nsDocShell52::SetDeviceSizeIsPageSize(bool aDeviceSizeIsPageSize) {
  // 153 reports page-sized device metrics for the responsive design pane.
  BrowsingContext* bc = mDocShell->mBrowsingContext;
  if (!XRE_IsParentProcess() || !bc->IsTop()) {
    return NS_ERROR_NOT_AVAILABLE;
  }
  return bc->SetInRDMPane(aDeviceSizeIsPageSize);
}

void nsDocShell52::SetOpener(nsITabParent* aOpener) {}

nsITabParent* nsDocShell52::GetOpener() { return nullptr; }

void nsDocShell52::NotifyJSRunToCompletionStart(
    const char* aReason, const char16_t* aFunctionName,
    const char16_t* aFileName, uint32_t aLineNumber,
    JS::Handle<JS::Value> aAsyncStack, const char* aAsyncCause) {}

void nsDocShell52::NotifyJSRunToCompletionStop() {}

NS_IMETHODIMP
nsDocShell52::GetScriptableTabChild(nsITabChild** aTabChild) {
  NS_ENSURE_ARG_POINTER(aTabChild);
  nsCOMPtr<nsITabChild> tabChild = GetTabChild();
  tabChild.forget(aTabChild);
  return NS_OK;
}

already_AddRefed<nsITabChild> nsDocShell52::GetTabChild() {
  nsCOMPtr<nsIBrowserChild> browserChild = mDocShell->GetBrowserChild();
  nsCOMPtr<nsITabChild> tabChild = do_QueryInterface(browserChild);
  return tabChild.forget();
}

nsICommandManager* nsDocShell52::GetCommandManager() {
  return mDocShell->GetCommandManager();
}

NS_IMETHODIMP
nsDocShell52::GetTouchEventsOverride(uint32_t* aTouchEventsOverride) {
  NS_ENSURE_ARG_POINTER(aTouchEventsOverride);
  switch (mDocShell->mBrowsingContext->TouchEventsOverride()) {
    case TouchEventsOverride::Disabled:
      *aTouchEventsOverride = nsIDocShell::TOUCHEVENTS_OVERRIDE_DISABLED;
      break;
    case TouchEventsOverride::Enabled:
      *aTouchEventsOverride = nsIDocShell::TOUCHEVENTS_OVERRIDE_ENABLED;
      break;
    default:
      *aTouchEventsOverride = nsIDocShell::TOUCHEVENTS_OVERRIDE_NONE;
      break;
  }
  return NS_OK;
}

NS_IMETHODIMP
nsDocShell52::SetTouchEventsOverride(uint32_t aTouchEventsOverride) {
  TouchEventsOverride value;
  switch (aTouchEventsOverride) {
    case nsIDocShell::TOUCHEVENTS_OVERRIDE_DISABLED:
      value = TouchEventsOverride::Disabled;
      break;
    case nsIDocShell::TOUCHEVENTS_OVERRIDE_ENABLED:
      value = TouchEventsOverride::Enabled;
      break;
    case nsIDocShell::TOUCHEVENTS_OVERRIDE_NONE:
      value = TouchEventsOverride::None;
      break;
    default:
      return NS_ERROR_INVALID_ARG;
  }
  // The override lives on the top browsing context, set by the parent.
  if (!XRE_IsParentProcess()) {
    return NS_ERROR_NOT_AVAILABLE;
  }
  ErrorResult rv;
  mDocShell->mBrowsingContext->Top()->Canonical()->SetTouchEventsOverride(
      value, rv);
  return rv.StealNSResult();
}

NS_IMETHODIMP
nsDocShell52::GetProcessLockReason(uint32_t* aProcessLockReason) {
  NS_ENSURE_ARG_POINTER(aProcessLockReason);
  *aProcessLockReason = nsIDocShell::PROCESS_LOCK_NONE;
  return NS_OK;
}

NS_IMPL_DOCSHELLTREEITEM_52(nsDocShell52,
                             static_cast<nsIDocShellTreeItem153*>(mDocShell.get()))

//*****************************************************************************
// nsDocShell52: 52 nsIRefreshURI
//*****************************************************************************

NS_IMETHODIMP
nsDocShell52::RefreshURI(nsIURI* aURI, int32_t aMillis, bool aRepeat,
                         bool aMetaRefresh, nsIPrincipal52* aPrincipal) {
  // 153 refreshes once; 52's repeating refresh is not supported.
  nsCOMPtr<nsIPrincipal> principal = do_QueryInterface(aPrincipal);
  return mDocShell->RefreshURI(aURI, principal,
                               aMillis > 0 ? uint32_t(aMillis) : 0);
}

NS_IMETHODIMP
nsDocShell52::ForceRefreshURI(nsIURI* aURI, int32_t aMillis,
                              bool aMetaRefresh, nsIPrincipal52* aPrincipal) {
  nsCOMPtr<nsIPrincipal> principal = do_QueryInterface(aPrincipal);
  return mDocShell->ForceRefreshURI(aURI, principal,
                                    aMillis > 0 ? uint32_t(aMillis) : 0);
}

NS_IMETHODIMP
nsDocShell52::SetupRefreshURI(nsIChannel* aChannel) {
  nsCOMPtr<nsIHttpChannel153> httpChannel = do_QueryInterface(aChannel);
  if (!httpChannel) {
    return NS_OK;
  }
  nsAutoCString refreshHeader;
  nsresult rv =
      httpChannel->GetResponseHeader("refresh"_ns, refreshHeader);
  if (NS_FAILED(rv) || refreshHeader.IsEmpty()) {
    return rv;
  }
  rv = SetupRefreshURIFromHeader(nullptr, nullptr, refreshHeader);
  return NS_SUCCEEDED(rv) ? NS_REFRESHURI_HEADER_FOUND : rv;
}

NS_IMETHODIMP
nsDocShell52::SetupRefreshURIFromHeader(nsIURI* aBaseURI,
                                        nsIPrincipal52* aPrincipal,
                                        const nsACString& aHeader) {
  // 153 resolves the refresh URI against the current document and uses its
  // principal, which is what 52's callers passed.
  RefPtr<Document> doc = mDocShell->GetDocument();
  if (!doc) {
    return NS_ERROR_NOT_AVAILABLE;
  }
  mDocShell->SetupRefreshURIFromHeader(doc, NS_ConvertUTF8toUTF16(aHeader));
  return NS_OK;
}

//*****************************************************************************
// nsDocShell52: 52 nsIWebPageDescriptor
//*****************************************************************************

NS_IMETHODIMP
nsDocShell52::LoadPage(nsISupports* aPageDescriptor, uint32_t aDisplayType) {
  // The descriptor is the docshell whose current entry is loaded again, as
  // 52's descriptor was a copy of that docshell's entry.
  nsCOMPtr<nsIDocShell153> other = do_QueryInterface(aPageDescriptor);
  if (!other) {
    return NS_ERROR_INVALID_POINTER;
  }
  nsCOMPtr<nsIURI> uri;
  nsCOMPtr<nsIWebNavigation153> otherNav = do_QueryInterface(other);
  otherNav->GetCurrentURI(getter_AddRefs(uri));
  if (!uri) {
    return NS_ERROR_INVALID_POINTER;
  }
  nsAutoCString spec;
  nsresult rv = uri->GetSpec(spec);
  NS_ENSURE_SUCCESS(rv, rv);
  if (aDisplayType == nsIWebPageDescriptor::DISPLAY_AS_SOURCE &&
      !StringBeginsWith(spec, "view-source:"_ns)) {
    spec.InsertLiteral("view-source:", 0);
  }
  return mDocShell->LoadPageAsViewSource(other, NS_ConvertUTF8toUTF16(spec));
}

NS_IMETHODIMP
nsDocShell52::GetCurrentDescriptor(nsISupports** aPageDescriptor) {
  NS_ENSURE_ARG_POINTER(aPageDescriptor);
  if (!mDocShell->mActiveEntry) {
    *aPageDescriptor = nullptr;
    return NS_ERROR_NOT_AVAILABLE;
  }
  nsCOMPtr<nsISupports> descriptor =
      do_QueryInterface(static_cast<nsIDocShell153*>(mDocShell));
  descriptor.forget(aPageDescriptor);
  return NS_OK;
}

//*****************************************************************************
// nsDocShellTreeItem52
//*****************************************************************************

nsDocShellTreeItem52::nsDocShellTreeItem52(nsIDocShellTreeItem153* aItem)
    : mItem(aItem) {}

NS_IMPL_ADDREF(nsDocShellTreeItem52)
NS_IMPL_RELEASE(nsDocShellTreeItem52)

NS_IMETHODIMP
nsDocShellTreeItem52::QueryInterface(REFNSIID aIID, void** aResult) {
  if (aIID.Equals(NS_GET_IID(nsIDocShellTreeItem))) {
    NS_ADDREF_THIS();
    *aResult = static_cast<nsIDocShellTreeItem*>(this);
    return NS_OK;
  }
  return mItem->QueryInterface(aIID, aResult);
}

NS_IMPL_DOCSHELLTREEITEM_52(nsDocShellTreeItem52, mItem)

//*****************************************************************************
// nsDocShellTreeOwner52
//*****************************************************************************

nsDocShellTreeOwner52::nsDocShellTreeOwner52(nsIDocShellTreeOwner153* aOwner)
    : mOwner(aOwner) {}

NS_IMPL_ADDREF(nsDocShellTreeOwner52)
NS_IMPL_RELEASE(nsDocShellTreeOwner52)

NS_IMETHODIMP
nsDocShellTreeOwner52::QueryInterface(REFNSIID aIID, void** aResult) {
  if (aIID.Equals(NS_GET_IID(nsIDocShellTreeOwner))) {
    NS_ADDREF_THIS();
    *aResult = static_cast<nsIDocShellTreeOwner*>(this);
    return NS_OK;
  }
  return mOwner->QueryInterface(aIID, aResult);
}

NS_IMETHODIMP
nsDocShellTreeOwner52::ContentShellAdded(nsIDocShellTreeItem* aContentShell,
                                         bool aPrimary, bool aTargetable,
                                         const nsAString& aID) {
  nsCOMPtr<nsIDocShellTreeItem153> shell = do_QueryInterface(aContentShell);
  NS_ENSURE_ARG(shell);
  return mOwner->ContentShellAdded(shell, aPrimary);
}

NS_IMETHODIMP
nsDocShellTreeOwner52::ContentShellRemoved(
    nsIDocShellTreeItem* aContentShell) {
  nsCOMPtr<nsIDocShellTreeItem153> shell = do_QueryInterface(aContentShell);
  NS_ENSURE_ARG(shell);
  return mOwner->ContentShellRemoved(shell);
}

NS_IMETHODIMP
nsDocShellTreeOwner52::GetPrimaryContentShell(
    nsIDocShellTreeItem** aPrimaryContentShell) {
  nsCOMPtr<nsIDocShellTreeItem153> shell;
  nsresult rv = mOwner->GetPrimaryContentShell(getter_AddRefs(shell));
  NS_ENSURE_SUCCESS(rv, rv);
  return Out52(shell, aPrimaryContentShell);
}

NS_IMETHODIMP
nsDocShellTreeOwner52::TabParentAdded(nsITabParent* aTab, bool aPrimary) {
  nsCOMPtr<nsIRemoteTab> tab = do_QueryInterface(aTab);
  NS_ENSURE_ARG(tab);
  return mOwner->RemoteTabAdded(tab, aPrimary);
}

NS_IMETHODIMP
nsDocShellTreeOwner52::TabParentRemoved(nsITabParent* aTab) {
  nsCOMPtr<nsIRemoteTab> tab = do_QueryInterface(aTab);
  NS_ENSURE_ARG(tab);
  return mOwner->RemoteTabRemoved(tab);
}

NS_IMETHODIMP
nsDocShellTreeOwner52::GetPrimaryTabParent(nsITabParent** aTab) {
  nsCOMPtr<nsIRemoteTab> tab;
  nsresult rv = mOwner->GetPrimaryRemoteTab(getter_AddRefs(tab));
  NS_ENSURE_SUCCESS(rv, rv);
  return Out52(tab, aTab);
}

MOZ_CAN_RUN_SCRIPT_BOUNDARY NS_IMETHODIMP nsDocShellTreeOwner52::SizeShellTo(
    nsIDocShellTreeItem* aShell, int32_t aCX, int32_t aCY) {
  nsCOMPtr<nsIDocShellTreeItem153> shell = do_QueryInterface(aShell);
  NS_ENSURE_ARG(shell);
  nsCOMPtr<nsIDocShellTreeOwner153> owner = mOwner;
  return owner->SizeShellTo(shell, aCX, aCY);
}

NS_IMETHODIMP
nsDocShellTreeOwner52::GetTargetableShellCount(uint32_t* aCount) {
  // 153 owners track only their primary content shell, which was the
  // targetable one in 52 windows.
  NS_ENSURE_ARG_POINTER(aCount);
  nsCOMPtr<nsIDocShellTreeItem153> shell;
  mOwner->GetPrimaryContentShell(getter_AddRefs(shell));
  *aCount = shell ? 1 : 0;
  return NS_OK;
}

//*****************************************************************************
// nsWebNavigation52
//*****************************************************************************

nsWebNavigation52::nsWebNavigation52(nsIWebNavigation153* aNavigation)
    : mNavigation(aNavigation) {}

NS_IMPL_ADDREF(nsWebNavigation52)
NS_IMPL_RELEASE(nsWebNavigation52)

NS_IMETHODIMP
nsWebNavigation52::QueryInterface(REFNSIID aIID, void** aResult) {
  if (aIID.Equals(NS_GET_IID(nsIWebNavigation))) {
    NS_ADDREF_THIS();
    *aResult = static_cast<nsIWebNavigation*>(this);
    return NS_OK;
  }
  return mNavigation->QueryInterface(aIID, aResult);
}

MOZ_CAN_RUN_SCRIPT_BOUNDARY NS_IMETHODIMP nsWebNavigation52::GoBack() {
  nsCOMPtr<nsIWebNavigation153> nav = mNavigation;
  return nav->GoBack(false, false);
}

MOZ_CAN_RUN_SCRIPT_BOUNDARY NS_IMETHODIMP nsWebNavigation52::GoForward() {
  nsCOMPtr<nsIWebNavigation153> nav = mNavigation;
  return nav->GoForward(false, false);
}

MOZ_CAN_RUN_SCRIPT_BOUNDARY NS_IMETHODIMP
nsWebNavigation52::GotoIndex(int32_t aIndex) {
  nsCOMPtr<nsIWebNavigation153> nav = mNavigation;
  return nav->GotoIndex(aIndex, false);
}

NS_IMETHODIMP
nsWebNavigation52::LoadURI(const char16_t* aURI, uint32_t aLoadFlags,
                           nsIURI* aReferrer, nsIInputStream* aPostData,
                           nsIInputStream* aHeaders) {
  return LoadURIWithOptions(aURI, aLoadFlags, aReferrer,
                            kReferrerPolicyUnset52, aPostData, aHeaders,
                            nullptr);
}

NS_IMETHODIMP
nsWebNavigation52::LoadURIWithOptions(const char16_t* aURI,
                                      uint32_t aLoadFlags, nsIURI* aReferrer,
                                      uint32_t aReferrerPolicy,
                                      nsIInputStream* aPostData,
                                      nsIInputStream* aHeaders,
                                      nsIURI* aBaseURI) {
  NS_ENSURE_ARG(aURI);
  LoadURIOptions options;
  // 52 docshells used the referrer's principal for a load with a referrer
  // and the system principal for one without (chrome-initiated loads).
  if (aReferrer) {
    options.mTriggeringPrincipal =
        BasePrincipal::CreateContentPrincipal(aReferrer, OriginAttributes());
  } else {
    options.mTriggeringPrincipal = nsContentUtils::GetSystemPrincipal();
  }
  // 52's LOAD_FLAGS_ALLOW_MIXED_CONTENT has no 153 counterpart; the bit is
  // free in 153. 52 had no top-level data: blocking.
  options.mLoadFlags = (aLoadFlags & ~kLoadFlagsAllowMixedContent52) |
                       nsIWebNavigation153::LOAD_FLAGS_FORCE_ALLOW_DATA_URI;
  if (aReferrer) {
    // 52's REFERRER_POLICY_* values are one below nsIReferrerInfo's.
    nsIReferrerInfo::ReferrerPolicyIDL policy = nsIReferrerInfo::EMPTY;
    if (aReferrerPolicy != kReferrerPolicyUnset52 &&
        aReferrerPolicy <=
            nsIHttpChannel::REFERRER_POLICY_STRICT_ORIGIN_WHEN_XORIGIN) {
      policy = nsIReferrerInfo::ReferrerPolicyIDL(aReferrerPolicy + 1);
    }
    RefPtr<ReferrerInfo> referrerInfo = new ReferrerInfo();
    nsresult rv = referrerInfo->Init(policy, true, aReferrer);
    NS_ENSURE_SUCCESS(rv, rv);
    options.mReferrerInfo = referrerInfo;
  }
  options.mPostData = aPostData;
  options.mHeaders = aHeaders;
  options.mBaseURI = aBaseURI;
  return mNavigation->FixupAndLoadURIString(nsDependentString(aURI), options);
}

NS_IMETHODIMP
nsWebNavigation52::GetDocument(nsIDOMDocument** aDocument) {
  RefPtr<Document> doc;
  nsresult rv = mNavigation->GetDocument(getter_AddRefs(doc));
  NS_ENSURE_SUCCESS(rv, rv);
  return Out52(ToSupports(doc), aDocument);
}

NS_IMETHODIMP
nsWebNavigation52::GetReferringURI(nsIURI** aReferringURI) {
  NS_ENSURE_ARG_POINTER(aReferringURI);
  *aReferringURI = nullptr;
  nsCOMPtr<nsIDocShell153> docShell = do_QueryInterface(mNavigation);
  if (!docShell) {
    nsCOMPtr<nsIInterfaceRequestor> requestor = do_QueryInterface(mNavigation);
    docShell = do_GetInterface(requestor);
  }
  if (!docShell) {
    return NS_OK;
  }
  nsCOMPtr<nsIReferrerInfo> referrerInfo =
      nsDocShell::Cast(docShell)->mReferrerInfo;
  if (referrerInfo) {
    referrerInfo->GetOriginalReferrer(aReferringURI);
  }
  return NS_OK;
}

NS_IMETHODIMP
nsWebNavigation52::GetSessionHistory(nsISHistory** aSessionHistory) {
  NS_ENSURE_ARG_POINTER(aSessionHistory);
  *aSessionHistory = nullptr;
  // The session history object lives in the parent process.
  if (!XRE_IsParentProcess()) {
    return NS_OK;
  }
  RefPtr<BrowsingContext> bc = BrowsingContext52(mNavigation);
  if (!bc) {
    return NS_OK;
  }
  nsCOMPtr<nsISHistory153> history = bc->Top()->Canonical()->GetSessionHistory();
  return Out52(history, aSessionHistory);
}

NS_IMETHODIMP
nsWebNavigation52::SetSessionHistory(nsISHistory* aSessionHistory) {
  // 52 chrome gave a <browser>'s docshell a new session history object; 153
  // creates the browsing context's own one, which this asks for.
  if (!aSessionHistory) {
    return NS_OK;
  }
  RefPtr<BrowsingContext> bc = BrowsingContext52(mNavigation);
  if (!bc) {
    return NS_ERROR_NOT_AVAILABLE;
  }
  bc->Top()->InitSessionHistory();
  return NS_OK;
}

NS_IMETHODIMP
nsWebNavigation52::SetOriginAttributesBeforeLoading(
    JS::Handle<JS::Value> aOriginAttributes) {
  nsCOMPtr<nsIDocShell153> docShell = do_QueryInterface(mNavigation);
  if (!docShell) {
    nsCOMPtr<nsIInterfaceRequestor> requestor = do_QueryInterface(mNavigation);
    docShell = do_GetInterface(requestor);
  }
  NS_ENSURE_TRUE(docShell, NS_ERROR_NOT_AVAILABLE);
  if (!aOriginAttributes.isObject()) {
    return NS_ERROR_INVALID_ARG;
  }
  AutoJSAPI jsapi;
  if (!jsapi.Init(&aOriginAttributes.toObject())) {
    return NS_ERROR_UNEXPECTED;
  }
  return docShell->SetOriginAttributes(aOriginAttributes, jsapi.cx());
}

//*****************************************************************************
// nsLoadContext52
//*****************************************************************************

nsLoadContext52::nsLoadContext52(nsILoadContext153* aLoadContext)
    : mLoadContext(aLoadContext) {}

NS_IMPL_ADDREF(nsLoadContext52)
NS_IMPL_RELEASE(nsLoadContext52)

NS_IMETHODIMP
nsLoadContext52::QueryInterface(REFNSIID aIID, void** aResult) {
  if (aIID.Equals(NS_GET_IID(nsILoadContext))) {
    NS_ADDREF_THIS();
    *aResult = static_cast<nsILoadContext*>(this);
    return NS_OK;
  }
  return mLoadContext->QueryInterface(aIID, aResult);
}

NS_IMETHODIMP
nsLoadContext52::GetTopFrameElement(nsIDOMElement** aTopFrameElement) {
  RefPtr<Element> element;
  nsresult rv = mLoadContext->GetTopFrameElement(getter_AddRefs(element));
  NS_ENSURE_SUCCESS(rv, rv);
  return Out52(ToSupports(element), aTopFrameElement);
}

NS_IMETHODIMP
nsLoadContext52::GetNestedFrameId(uint64_t* aNestedFrameId) {
  NS_ENSURE_ARG_POINTER(aNestedFrameId);
  *aNestedFrameId = 0;
  return NS_OK;
}

NS_IMETHODIMP
nsLoadContext52::GetIsInIsolatedMozBrowserElement(bool* aResult) {
  NS_ENSURE_ARG_POINTER(aResult);
  *aResult = false;
  return NS_OK;
}

NS_IMETHODIMP
nsLoadContext52::GetAppId(uint32_t* aAppId) {
  NS_ENSURE_ARG_POINTER(aAppId);
  *aAppId = kNoAppId52;
  return NS_OK;
}

NS_IMETHODIMP
nsLoadContext52::GetOriginAttributes(
    JS::MutableHandle<JS::Value> aOriginAttributes) {
  // XPConnect wraps the value for the caller's compartment.
  AutoJSAPI jsapi;
  if (!jsapi.Init(xpc::PrivilegedJunkScope())) {
    return NS_ERROR_UNEXPECTED;
  }
  return mLoadContext->GetScriptableOriginAttributes(jsapi.cx(),
                                                     aOriginAttributes);
}

NS_IMETHODIMP
nsLoadContext52::IsTrackingProtectionOn(bool* aResult) {
  return mLoadContext->GetUseTrackingProtection(aResult);
}

// 52's non-virtual helper on nsILoadContext.
bool nsILoadContext::GetOriginAttributes(
    mozilla::DocShellOriginAttributes& aAttrs) {
  nsCOMPtr<nsILoadContext153> loadContext = do_QueryInterface(this);
  if (!loadContext) {
    return false;
  }
  loadContext->GetOriginAttributes(aAttrs);
  return true;
}

// Members both declarations share.

NS_IMETHODIMP
nsDocShellTreeItem52::GetName(nsAString& aName) {
  return mItem->GetName(aName);
}

NS_IMETHODIMP
nsDocShellTreeItem52::SetName(const nsAString& aName) {
  return mItem->SetName(aName);
}

NS_IMETHODIMP
nsDocShellTreeItem52::NameEquals(const nsAString& name, bool *_retval) {
  return mItem->NameEquals(name, _retval);
}

NS_IMETHODIMP
nsDocShellTreeItem52::GetItemType(int32_t *aItemType) {
  return mItem->GetItemType(aItemType);
}

int32_t
nsDocShellTreeItem52::ItemType() {
  return mItem->ItemType();
}

mozilla::dom::Document *
nsDocShellTreeItem52::GetDocument() {
  return mItem->GetDocument();
}

nsPIDOMWindowOuter *
nsDocShellTreeItem52::GetWindow() {
  return mItem->GetWindow();
}

NS_IMETHODIMP
nsDocShellTreeOwner52::GetPrimaryContentSize(int32_t *width, int32_t *height) {
  return mOwner->GetPrimaryContentSize(width, height);
}

NS_IMETHODIMP
nsDocShellTreeOwner52::SetPrimaryContentSize(int32_t width, int32_t height) {
  return mOwner->SetPrimaryContentSize(width, height);
}

NS_IMETHODIMP
nsDocShellTreeOwner52::GetRootShellSize(int32_t *width, int32_t *height) {
  return mOwner->GetRootShellSize(width, height);
}

NS_IMETHODIMP
nsDocShellTreeOwner52::SetRootShellSize(int32_t width, int32_t height) {
  return mOwner->SetRootShellSize(width, height);
}

NS_IMETHODIMP
nsDocShellTreeOwner52::SetPersistence(bool aPersistPosition, bool aPersistSize, bool aPersistSizeMode) {
  return mOwner->SetPersistence(aPersistPosition, aPersistSize, aPersistSizeMode);
}

NS_IMETHODIMP
nsDocShellTreeOwner52::GetPersistence(bool *aPersistPosition, bool *aPersistSize, bool *aPersistSizeMode) {
  return mOwner->GetPersistence(aPersistPosition, aPersistSize, aPersistSizeMode);
}

NS_IMETHODIMP
nsDocShellTreeOwner52::GetHasPrimaryContent(bool *aHasPrimaryContent) {
  return mOwner->GetHasPrimaryContent(aHasPrimaryContent);
}

NS_IMETHODIMP
nsWebNavigation52::GetCanGoBack(bool *aCanGoBack) {
  return mNavigation->GetCanGoBack(aCanGoBack);
}

NS_IMETHODIMP
nsWebNavigation52::GetCanGoForward(bool *aCanGoForward) {
  return mNavigation->GetCanGoForward(aCanGoForward);
}

NS_IMETHODIMP
nsWebNavigation52::Reload(uint32_t aReloadFlags) {
  return mNavigation->Reload(aReloadFlags);
}

NS_IMETHODIMP
nsWebNavigation52::Stop(uint32_t aStopFlags) {
  return mNavigation->Stop(aStopFlags);
}

NS_IMETHODIMP
nsWebNavigation52::GetCurrentURI(nsIURI **aCurrentURI) {
  return mNavigation->GetCurrentURI(aCurrentURI);
}

NS_IMETHODIMP
nsLoadContext52::GetAssociatedWindow(mozIDOMWindowProxy **aAssociatedWindow) {
  return mLoadContext->GetAssociatedWindow(aAssociatedWindow);
}

NS_IMETHODIMP
nsLoadContext52::GetTopWindow(mozIDOMWindowProxy **aTopWindow) {
  return mLoadContext->GetTopWindow(aTopWindow);
}

NS_IMETHODIMP
nsLoadContext52::GetIsContent(bool *aIsContent) {
  return mLoadContext->GetIsContent(aIsContent);
}

NS_IMETHODIMP
nsLoadContext52::GetUsePrivateBrowsing(bool *aUsePrivateBrowsing) {
  return mLoadContext->GetUsePrivateBrowsing(aUsePrivateBrowsing);
}

NS_IMETHODIMP
nsLoadContext52::SetUsePrivateBrowsing(bool aUsePrivateBrowsing) {
  return mLoadContext->SetUsePrivateBrowsing(aUsePrivateBrowsing);
}

NS_IMETHODIMP
nsLoadContext52::GetUseRemoteTabs(bool *aUseRemoteTabs) {
  return mLoadContext->GetUseRemoteTabs(aUseRemoteTabs);
}

NS_IMETHODIMP
nsLoadContext52::SetPrivateBrowsing(bool aInPrivateBrowsing) {
  return mLoadContext->SetPrivateBrowsing(aInPrivateBrowsing);
}

NS_IMETHODIMP
nsLoadContext52::SetRemoteTabs(bool aUseRemoteTabs) {
  return mLoadContext->SetRemoteTabs(aUseRemoteTabs);
}
