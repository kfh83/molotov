/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "nsSecureBrowserUI.h"

#include "mozilla/Assertions.h"
#include "mozilla/Logging.h"
#include "mozilla/dom/Document.h"
#include "nsContentUtils.h"
#include "nsIChannel.h"
#include "nsDocShell.h"
#include "nsIDocShellTreeItem.h"
#include "nsIInterfaceRequestorUtils.h"
#include "nsIClassInfoImpl.h"
#include "nsITransportSecurityInfo.h"
#include "nsIWebProgress.h"
#include "nsNetUtil.h"
#include "mozilla/dom/CanonicalBrowsingContext.h"
#include "mozilla/dom/WindowGlobalParent.h"
#include "mozilla/dom/Element.h"
#include "nsIBrowser.h"
#include "nsPIDOMWindow.h"
#include "nsPIDOMWindowInlines.h"
#include "nsXULAppAPI.h"

using namespace mozilla;
using namespace mozilla::dom;

LazyLogModule gSecureBrowserUILog("nsSecureBrowserUI");

nsSecureBrowserUI::nsSecureBrowserUI(CanonicalBrowsingContext* aBrowsingContext)
    : mState(0), mStandalone(false) {
  MOZ_ASSERT(NS_IsMainThread());

  // The BrowsingContext will own the SecureBrowserUI object, we keep a weak
  // ref.
  mBrowsingContextId = aBrowsingContext->Id();
}

// Created through @mozilla.org/secure_browser_ui;1 as 52 code does; bound to
// a browsing context by init().
nsSecureBrowserUI::nsSecureBrowserUI()
    : mState(0), mBrowsingContextId(0), mStandalone(true) {
  MOZ_ASSERT(NS_IsMainThread());
}

// The class info lists both twins so every wrapper sees the 52 members
// (init, setDocShell, SSLStatus) and the later ones (isSecureContext, secInfo).
NS_IMPL_CLASSINFO(nsSecureBrowserUI, nullptr, 0, NS_SECURE_BROWSER_UI_CID)
NS_IMPL_ISUPPORTS_CI(nsSecureBrowserUI, nsISecureBrowserUI153,
                     nsISecureBrowserUI, nsISSLStatusProvider,
                     nsISupportsWeakReference)

// The security state is computed by the object the top-level
// CanonicalBrowsingContext owns (RecomputeSecurityFlags). A standalone object
// made by 52 code follows the top-level browsing context of the window it is
// initialized with and reports that context's state.
NS_IMETHODIMP
nsSecureBrowserUI::Init(mozIDOMWindowProxy* aWindow) {
  MOZ_ASSERT(NS_IsMainThread());
  if (!mStandalone) {
    return NS_OK;
  }
  NS_ENSURE_ARG(aWindow);
  if (!XRE_IsParentProcess()) {
    return NS_ERROR_NOT_AVAILABLE;
  }
  nsCOMPtr<nsPIDOMWindowOuter> win = nsPIDOMWindowOuter::From(aWindow);
  RefPtr<BrowsingContext> bc = win ? win->GetBrowsingContext() : nullptr;
  if (!bc) {
    return NS_ERROR_INVALID_ARG;
  }
  mBrowsingContextId = bc->Top()->Id();
  return NS_OK;
}

NS_IMETHODIMP
nsSecureBrowserUI::SetDocShell(nsIDocShell* aDocShell) {
  MOZ_ASSERT(NS_IsMainThread());
  if (!mStandalone || !aDocShell) {
    return NS_OK;
  }
  if (!XRE_IsParentProcess()) {
    return NS_ERROR_NOT_AVAILABLE;
  }
  nsCOMPtr<nsIDocShell153> docShell = do_QueryInterface(aDocShell);
  if (!docShell) {
    return NS_ERROR_INVALID_ARG;
  }
  RefPtr<BrowsingContext> bc =
      nsDocShell::Cast(docShell)->GetBrowsingContext();
  if (!bc) {
    return NS_ERROR_INVALID_ARG;
  }
  mBrowsingContextId = bc->Top()->Id();
  return NS_OK;
}

NS_IMETHODIMP
nsSecureBrowserUI::GetState(uint32_t* aState) {
  MOZ_ASSERT(NS_IsMainThread());
  NS_ENSURE_ARG(aState);

  if (mStandalone) {
    RefPtr<CanonicalBrowsingContext> ctx =
        CanonicalBrowsingContext::Get(mBrowsingContextId);
    nsCOMPtr<nsISecureBrowserUI> owner =
        ctx ? ctx->GetSecureBrowserUI() : nullptr;
    if (!owner) {
      *aState = nsIWebProgressListener::STATE_IS_INSECURE;
      return NS_OK;
    }
    return owner->GetState(aState);
  }

  MOZ_LOG(gSecureBrowserUILog, LogLevel::Debug,
          ("GetState %p mState: %x", this, mState));
  *aState = mState;
  return NS_OK;
}

void nsSecureBrowserUI::RecomputeSecurityFlags() {
  // Our BrowsingContext either has a new WindowGlobalParent, or the
  // existing one has mutated its security state.
  // Recompute our security state and fire notifications to listeners

  RefPtr<WindowGlobalParent> win = GetCurrentWindow();
  mState = nsIWebProgressListener::STATE_IS_INSECURE;

  // Only https is considered secure (it is possible to have e.g. an http URI
  // with a channel that has a securityInfo that indicates the connection is
  // secure - e.g. h2/alt-svc or by visiting an http URI over an https proxy).
  nsCOMPtr<nsITransportSecurityInfo> securityInfo;
  if (win && win->GetIsSecure()) {
    nsCOMPtr<nsIChannel> docChannel = win->GetDocumentChannel();
    if (nsCOMPtr<nsIChannel153> chan = do_QueryInterface(docChannel)) {
      nsresult rv = chan->GetSecurityInfo(getter_AddRefs(securityInfo));
      if (NS_SUCCEEDED(rv) && securityInfo) {
        MOZ_LOG(gSecureBrowserUILog, LogLevel::Debug,
                ("  we have a security info %p", securityInfo.get()));

        rv = securityInfo->GetSecurityState(&mState);

        // If the security state is STATE_IS_INSECURE, the TLS handshake never
        // completed. Don't set any further state.
        if (NS_SUCCEEDED(rv) &&
            mState != nsIWebProgressListener::STATE_IS_INSECURE) {
          MOZ_LOG(gSecureBrowserUILog, LogLevel::Debug,
                  ("  set mTopLevelSecurityInfo"));
          bool isEV;
          rv = securityInfo->GetIsExtendedValidation(&isEV);
          if (NS_SUCCEEDED(rv) && isEV) {
            MOZ_LOG(gSecureBrowserUILog, LogLevel::Debug, ("  is EV"));
            mState |= nsIWebProgressListener::STATE_IDENTITY_EV_TOPLEVEL;
          }
        }
      }
    }
  }

  // Add upgraded-state flags when request has been
  // upgraded with HTTPS-Only Mode
  if (win) {
    // Check if top-level load has been upgraded
    uint32_t httpsOnlyStatus = win->HttpsOnlyStatus();
    if (!(httpsOnlyStatus & nsILoadInfo153::HTTPS_ONLY_UNINITIALIZED) &&
        !(httpsOnlyStatus & nsILoadInfo153::HTTPS_ONLY_EXEMPT)) {
      mState |= nsIWebProgressListener153::STATE_HTTPS_ONLY_MODE_UPGRADED;
    }
    if (httpsOnlyStatus & nsILoadInfo153::HTTPS_ONLY_UPGRADED_HTTPS_FIRST) {
      if (NS_URISchemeIs(win->GetDocumentURI(), "https")) {
        mState |= nsIWebProgressListener153::STATE_HTTPS_ONLY_MODE_UPGRADED_FIRST;
      } else {
        mState |= nsIWebProgressListener153::STATE_HTTPS_ONLY_MODE_UPGRADE_FAILED;
      }
    }
    // Add the secruity flags from the window
    mState |= win->GetSecurityFlags();
  }

  // If we have loaded mixed content and this is a secure page,
  // then clear secure flags and add broken instead.
  static const uint32_t kLoadedMixedContentFlags =
      nsIWebProgressListener::STATE_LOADED_MIXED_DISPLAY_CONTENT |
      nsIWebProgressListener::STATE_LOADED_MIXED_ACTIVE_CONTENT;
  if (win && win->GetIsSecure() && (mState & kLoadedMixedContentFlags)) {
    // reset state security flag
    mState = mState >> 4 << 4;
    // set state security flag to broken, since there is mixed content
    mState |= nsIWebProgressListener::STATE_IS_BROKEN;
  }

  RefPtr<CanonicalBrowsingContext> ctx =
      CanonicalBrowsingContext::Get(mBrowsingContextId);
  if (!ctx) {
    return;
  }

  if (ctx->GetDocShell()) {
    nsDocShell* nativeDocShell = nsDocShell::Cast(ctx->GetDocShell());
    nativeDocShell->nsDocLoader::OnSecurityChange(nullptr, mState);
  } else if (ctx->GetWebProgress()) {
    ctx->GetWebProgress()->OnSecurityChange(ctx->GetWebProgress(), nullptr,
                                            mState);
  }
}

NS_IMETHODIMP
nsSecureBrowserUI::GetIsSecureContext(bool* aIsSecureContext) {
  MOZ_ASSERT(NS_IsMainThread());
  NS_ENSURE_ARG(aIsSecureContext);

  if (WindowGlobalParent* parent = GetCurrentWindow()) {
    *aIsSecureContext = parent->GetIsSecureContext();
  } else {
    *aIsSecureContext = false;
  }
  return NS_OK;
}

NS_IMETHODIMP
nsSecureBrowserUI::GetSecInfo(nsITransportSecurityInfo** result) {
  MOZ_ASSERT(NS_IsMainThread());
  NS_ENSURE_ARG_POINTER(result);

  if (WindowGlobalParent* parent = GetCurrentWindow()) {
    nsCOMPtr<nsIChannel> docChannel = parent->GetDocumentChannel();
    if (nsCOMPtr<nsIChannel153> chan = do_QueryInterface(docChannel)) {
      return chan->GetSecurityInfo(result);
    }
  }

  *result = nullptr;
  return NS_OK;
}

NS_IMETHODIMP
nsSecureBrowserUI::GetSSLStatus(nsISSLStatus** aSSLStatus) {
  MOZ_ASSERT(NS_IsMainThread());
  NS_ENSURE_ARG_POINTER(aSSLStatus);
  *aSSLStatus = nullptr;

  uint32_t state = 0;
  nsresult rv = GetState(&state);
  NS_ENSURE_SUCCESS(rv, rv);
  if (!(state & (nsIWebProgressListener::STATE_IS_SECURE |
                 nsIWebProgressListener::STATE_IS_BROKEN))) {
    return NS_OK;
  }

  nsCOMPtr<nsITransportSecurityInfo> securityInfo;
  rv = GetSecInfo(getter_AddRefs(securityInfo));
  NS_ENSURE_SUCCESS(rv, rv);
  nsCOMPtr<nsISSLStatusProvider> provider = do_QueryInterface(securityInfo);
  if (!provider) {
    return NS_OK;
  }
  return provider->GetSSLStatus(aSSLStatus);
}

WindowGlobalParent* nsSecureBrowserUI::GetCurrentWindow() {
  RefPtr<CanonicalBrowsingContext> ctx =
      CanonicalBrowsingContext::Get(mBrowsingContextId);
  if (!ctx) {
    return nullptr;
  }
  return ctx->GetCurrentWindowGlobal();
}
