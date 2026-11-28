/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

/*
 * Implementation of the "@mozilla.org/layout/content-policy;1" contract.
 */

#include "nsContentPolicy.h"

#include "mozilla/LoadInfo.h"
#include "mozilla/Logging.h"
#include "mozilla/NullPrincipal.h"
#include "mozilla/dom/PolicyContainer.h"
#include "mozilla/dom/nsCSPService.h"
#include "mozilla/dom/nsMixedContentBlocker.h"
#include "nsCOMArray.h"
#include "nsContentPolicyUtils.h"
#include "nsContentUtils.h"
#include "nsIBrowserChild.h"
#include "nsIContent.h"
#include "nsIContentSecurityPolicy.h"
#include "nsIImageLoadingContent.h"
#include "nsISupports.h"
#include "nsIURI.h"
#include "nsPIDOMWindow.h"
#include "nsXPCOM.h"

class nsIDOMWindow;

using mozilla::LogLevel;

NS_IMPL_ISUPPORTS(nsContentPolicy, nsIContentPolicy, nsIContentPolicy153)

static mozilla::LazyLogModule gConPolLog("nsContentPolicy");

nsresult NS_NewContentPolicy(nsIContentPolicy** aResult) {
  *aResult = new nsContentPolicy;
  NS_ADDREF(*aResult);
  return NS_OK;
}

nsContentPolicy::nsContentPolicy() : mPolicies(NS_CONTENTPOLICY_CATEGORY) {}

nsContentPolicy::~nsContentPolicy() = default;

#ifdef DEBUG
#  define WARN_IF_URI_UNINITIALIZED(uri, name)            \
    PR_BEGIN_MACRO                                        \
    if ((uri)) {                                          \
      nsAutoCString spec;                                 \
      (uri)->GetAsciiSpec(spec);                          \
      if (spec.IsEmpty()) {                               \
        NS_WARNING(name " is uninitialized, fix caller"); \
      }                                                   \
    }                                                     \
    PR_END_MACRO

#else  // ! defined(DEBUG)

#  define WARN_IF_URI_UNINITIALIZED(uri, name)

#endif  // defined(DEBUG)

inline nsresult nsContentPolicy::CheckPolicy(bool aShouldLoad,
                                             nsIURI* contentLocation,
                                             nsILoadInfo153* loadInfo,
                                             int16_t* decision) {
  nsCOMPtr<nsISupports> requestingContext = loadInfo->GetLoadingContext();
  // sanity-check passed-through parameters
  MOZ_ASSERT(decision, "Null out pointer");
  WARN_IF_URI_UNINITIALIZED(contentLocation, "Request URI");

#ifdef DEBUG
  {
    nsCOMPtr<nsINode> node(do_QueryInterface(requestingContext));
    nsCOMPtr<nsIDOMWindow> window(do_QueryInterface(requestingContext));
    nsCOMPtr<nsIBrowserChild> browserChild(
        do_QueryInterface(requestingContext));
    NS_ASSERTION(!requestingContext || node || window || browserChild,
                 "Context should be a DOM node, DOM window or a browserChild!");
  }
#endif

  nsCOMPtr<mozilla::dom::Document> doc;
  nsCOMPtr<nsIContent> node = do_QueryInterface(requestingContext);
  if (node) {
    doc = node->OwnerDoc();
  }
  if (!doc) {
    doc = do_QueryInterface(requestingContext);
  }

  /*
   * Enumerate mPolicies and ask each of them, taking the logical AND of
   * their permissions.
   */
  nsresult rv;
  const nsCOMArray<nsISupports>& entries = mPolicies.GetCachedEntries();
  if (doc) {
    if (nsCOMPtr<nsIContentSecurityPolicy153> csp = do_QueryInterface(
            PolicyContainer::GetCSP(doc->GetPolicyContainer()))) {
      csp->EnsureEventTarget(mozilla::GetMainThreadSerialEventTarget());
    }
  }

  int32_t count = entries.Count();
  for (int32_t i = 0; i < count; i++) {
    /* check the appropriate policy: 153 policies first, then policies that
     * only implement Firefox 52's interface */
    if (nsCOMPtr<nsIContentPolicy153> policy = do_QueryInterface(entries[i])) {
      rv = aShouldLoad
               ? policy->ShouldLoad(contentLocation, loadInfo, decision)
               : policy->ShouldProcess(contentLocation, loadInfo, decision);
    } else if (nsCOMPtr<nsIContentPolicy> policy52 =
                   do_QueryInterface(entries[i])) {
      rv = NS_CP_Check52Policy(policy52, aShouldLoad, contentLocation,
                               loadInfo, decision);
    } else {
      continue;
    }

    if (NS_SUCCEEDED(rv) && NS_CP_REJECTED(*decision)) {
      /* policy says no, no point continuing to check */
      return NS_OK;
    }
  }

  // everyone returned failure, or no policies: sanitize result
  *decision = nsIContentPolicy::ACCEPT;
  return NS_OK;
}

// uses the parameters from ShouldXYZ to produce and log a message
// logType must be a literal string constant
#define LOG_CHECK(logType)                                                     \
  PR_BEGIN_MACRO                                                               \
  /* skip all this nonsense if the call failed or logging is disabled */       \
  if (NS_SUCCEEDED(rv) && MOZ_LOG_TEST(gConPolLog, LogLevel::Debug)) {         \
    const char* resultName;                                                    \
    if (decision) {                                                            \
      resultName = NS_CP_ResponseName(*decision);                              \
    } else {                                                                   \
      resultName = "(null ptr)";                                               \
    }                                                                          \
    MOZ_LOG(                                                                   \
        gConPolLog, LogLevel::Debug,                                           \
        ("Content Policy: " logType ": <%s> result=%s",                        \
         contentLocation ? contentLocation->GetSpecOrDefault().get() : "None", \
         resultName));                                                         \
  }                                                                            \
  PR_END_MACRO

NS_IMETHODIMP
nsContentPolicy::ShouldLoad(nsIURI* contentLocation, nsILoadInfo* loadInfo52,
                            int16_t* decision) {
  nsILoadInfo153* loadInfo = static_cast<nsILoadInfo153*>(loadInfo52);
  // ShouldProcess does not need a content location, but we do
  MOZ_ASSERT(contentLocation, "Must provide request location");
  nsresult rv = CheckPolicy(true, contentLocation, loadInfo, decision);
  LOG_CHECK("ShouldLoad");

  return rv;
}

NS_IMETHODIMP
nsContentPolicy::ShouldProcess(nsIURI* contentLocation, nsILoadInfo* loadInfo52,
                               int16_t* decision) {
  nsILoadInfo153* loadInfo = static_cast<nsILoadInfo153*>(loadInfo52);
  nsresult rv = CheckPolicy(false, contentLocation, loadInfo, decision);
  LOG_CHECK("ShouldProcess");

  return rv;
}

NS_IMPL_NSICONTENTPOLICY_52(nsContentPolicy)

// Firefox 52 passed policies external types only; types 153 added reach 52
// policies as the nearest 52 type, TYPE_OTHER where there is none (52
// policies treat unknown types as TYPE_OTHER).
static nsContentPolicyType ExternalTypeFor52(ExtContentPolicyType aType) {
  switch (aType) {
    case ExtContentPolicy::TYPE_UA_FONT:
      return nsIContentPolicy::TYPE_FONT;
    case ExtContentPolicy::TYPE_SAVEAS_DOWNLOAD:
    case ExtContentPolicy::TYPE_SPECULATIVE:
    case ExtContentPolicy::TYPE_PROXIED_WEBRTC_MEDIA:
    case ExtContentPolicy::TYPE_WEB_IDENTITY:
    case ExtContentPolicy::TYPE_WEB_TRANSPORT:
    case ExtContentPolicy::TYPE_JSON:
    case ExtContentPolicy::TYPE_TEXT:
      return nsIContentPolicy::TYPE_OTHER;
    default:
      return static_cast<nsContentPolicyType>(aType);
  }
}

nsresult NS_CP_Check52Policy(nsIContentPolicy* aPolicy, bool aShouldLoad,
                             nsIURI* aContentLocation,
                             nsILoadInfo153* aLoadInfo, int16_t* aDecision) {
  // The arguments 52's NS_CheckContent{Load,Process}Policy passed: the origin
  // is the loading principal's URI, the request principal the triggering
  // principal. 153 load infos carry no MIME type guess or extra.
  nsContentPolicyType type =
      ExternalTypeFor52(aLoadInfo->GetExternalContentPolicyType());
  nsCOMPtr<nsIURI> requestOrigin;
  if (nsIPrincipal* loadingPrincipal = aLoadInfo->GetLoadingPrincipal()) {
    requestOrigin = loadingPrincipal->GetURI();
  }
  nsCOMPtr<nsISupports> context = aLoadInfo->GetLoadingContext();
  nsCOMPtr<nsIPrincipal52> requestPrincipal =
      do_QueryInterface(aLoadInfo->TriggeringPrincipal());
  if (aShouldLoad) {
    return aPolicy->ShouldLoad(type, aContentLocation, requestOrigin, context,
                               EmptyCString(), nullptr, requestPrincipal,
                               aDecision);
  }
  return aPolicy->ShouldProcess(type, aContentLocation, requestOrigin, context,
                                EmptyCString(), nullptr, requestPrincipal,
                                aDecision);
}

nsresult NS_CP_LoadInfoFrom52(nsContentPolicyType aContentType,
                              nsIURI* aContentLocation, nsISupports* aContext,
                              nsIPrincipal* aRequestPrincipal,
                              nsILoadInfo** aLoadInfo) {
  // 52 callers name the context (a node or a window) and the principal that
  // asked for the load; 153 policies read both from a load info.
  nsCOMPtr<nsINode> node = do_QueryInterface(aContext);
  if (!node) {
    if (nsCOMPtr<nsPIDOMWindowOuter> outer = do_QueryInterface(aContext)) {
      if (aContentType == nsIContentPolicy::TYPE_DOCUMENT) {
        nsCOMPtr<nsIPrincipal> triggering = aRequestPrincipal;
        if (!triggering) {
          triggering = mozilla::NullPrincipal::CreateWithoutOriginAttributes();
        }
        RefPtr<mozilla::net::LoadInfo> loadInfo = new mozilla::net::LoadInfo(
            outer, aContentLocation, triggering, aContext,
            nsILoadInfo153::SEC_ALLOW_CROSS_ORIGIN_SEC_CONTEXT_IS_NULL, 0);
        nsCOMPtr<nsILoadInfo> result = loadInfo.get();
        result.forget(aLoadInfo);
        return NS_OK;
      }
      node = outer->GetExtantDoc();
    } else if (nsCOMPtr<nsPIDOMWindowInner> inner =
                   do_QueryInterface(aContext)) {
      node = inner->GetExtantDoc();
    }
  }

  nsCOMPtr<nsIPrincipal> loadingPrincipal =
      node ? node->NodePrincipal() : aRequestPrincipal;
  if (!loadingPrincipal) {
    // 52 allowed a check without any principal; 153 load infos need one.
    loadingPrincipal =
        mozilla::NullPrincipal::CreateWithoutOriginAttributes();
  }
  nsCOMPtr<nsIPrincipal> triggeringPrincipal =
      aRequestPrincipal ? aRequestPrincipal : loadingPrincipal.get();

  auto result = mozilla::net::LoadInfo::Create(
      loadingPrincipal, triggeringPrincipal, node,
      nsILoadInfo153::SEC_ALLOW_CROSS_ORIGIN_SEC_CONTEXT_IS_NULL, aContentType);
  if (result.isErr()) {
    return result.unwrapErr();
  }
  RefPtr<mozilla::net::LoadInfo> loadInfo = result.unwrap();
  nsCOMPtr<nsILoadInfo> out = loadInfo.get();
  out.forget(aLoadInfo);
  return NS_OK;
}
