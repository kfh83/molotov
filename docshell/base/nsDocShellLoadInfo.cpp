/* -*- Mode: C++; tab-width: 8; indent-tabs-mode: nil; c-basic-offset: 2 -*- */
/* vim: set ts=8 sts=2 et sw=2 tw=80: */
/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "nsDocShellLoadInfo.h"

#include "mozilla/dom/BrowsingContext.h"
#include "mozilla/dom/ReferrerInfo.h"
#include "nsDocShellLoadState.h"
#include "nsDocShellLoadTypes.h"
#include "nsIDocShell.h"
#include "nsIHttpChannel.h"
#include "nsIInputStream.h"
#include "nsIPrincipal.h"
#include "nsISHEntry.h"
#include "nsIURI.h"

using namespace mozilla;
using namespace mozilla::dom;

nsDocShellLoadInfo::nsDocShellLoadInfo()
  : mLoadReplace(false)
  , mInheritPrincipal(false)
  , mPrincipalIsExplicit(false)
  , mSendReferrer(true)
  , mReferrerPolicy(nsIHttpChannel::REFERRER_POLICY_DEFAULT)
  , mLoadType(nsIDocShellLoadInfo::loadNormal)
  , mIsSrcdocLoad(false)
{
}

nsDocShellLoadInfo::~nsDocShellLoadInfo()
{
}

NS_IMPL_ADDREF(nsDocShellLoadInfo)
NS_IMPL_RELEASE(nsDocShellLoadInfo)

NS_INTERFACE_MAP_BEGIN(nsDocShellLoadInfo)
  NS_INTERFACE_MAP_ENTRY_AMBIGUOUS(nsISupports, nsIDocShellLoadInfo)
  NS_INTERFACE_MAP_ENTRY(nsIDocShellLoadInfo)
NS_INTERFACE_MAP_END

NS_IMETHODIMP
nsDocShellLoadInfo::GetReferrer(nsIURI** aReferrer)
{
  NS_ENSURE_ARG_POINTER(aReferrer);

  *aReferrer = mReferrer;
  NS_IF_ADDREF(*aReferrer);
  return NS_OK;
}

NS_IMETHODIMP
nsDocShellLoadInfo::SetReferrer(nsIURI* aReferrer)
{
  mReferrer = aReferrer;
  return NS_OK;
}

NS_IMETHODIMP
nsDocShellLoadInfo::GetOriginalURI(nsIURI** aOriginalURI)
{
  NS_ENSURE_ARG_POINTER(aOriginalURI);

  *aOriginalURI = mOriginalURI;
  NS_IF_ADDREF(*aOriginalURI);
  return NS_OK;
}

NS_IMETHODIMP
nsDocShellLoadInfo::SetOriginalURI(nsIURI* aOriginalURI)
{
  mOriginalURI = aOriginalURI;
  return NS_OK;
}

NS_IMETHODIMP
nsDocShellLoadInfo::GetLoadReplace(bool* aLoadReplace)
{
  *aLoadReplace = mLoadReplace;
  return NS_OK;
}

NS_IMETHODIMP
nsDocShellLoadInfo::SetLoadReplace(bool aLoadReplace)
{
  mLoadReplace = aLoadReplace;
  return NS_OK;
}

NS_IMETHODIMP
nsDocShellLoadInfo::GetTriggeringPrincipal(nsIPrincipal52** aTriggeringPrincipal)
{
  NS_ENSURE_ARG_POINTER(aTriggeringPrincipal);
  NS_IF_ADDREF(*aTriggeringPrincipal = mTriggeringPrincipal);
  return NS_OK;
}

NS_IMETHODIMP
nsDocShellLoadInfo::SetTriggeringPrincipal(nsIPrincipal52* aTriggeringPrincipal)
{
  mTriggeringPrincipal = aTriggeringPrincipal;
  return NS_OK;
}

NS_IMETHODIMP
nsDocShellLoadInfo::GetInheritPrincipal(bool* aInheritPrincipal)
{
  NS_ENSURE_ARG_POINTER(aInheritPrincipal);
  *aInheritPrincipal = mInheritPrincipal;
  return NS_OK;
}

NS_IMETHODIMP
nsDocShellLoadInfo::SetInheritPrincipal(bool aInheritPrincipal)
{
  mInheritPrincipal = aInheritPrincipal;
  return NS_OK;
}

NS_IMETHODIMP
nsDocShellLoadInfo::GetPrincipalIsExplicit(bool* aPrincipalIsExplicit)
{
  *aPrincipalIsExplicit = mPrincipalIsExplicit;
  return NS_OK;
}

NS_IMETHODIMP
nsDocShellLoadInfo::SetPrincipalIsExplicit(bool aPrincipalIsExplicit)
{
  mPrincipalIsExplicit = aPrincipalIsExplicit;
  return NS_OK;
}

NS_IMETHODIMP
nsDocShellLoadInfo::GetLoadType(nsDocShellInfoLoadType* aLoadType)
{
  NS_ENSURE_ARG_POINTER(aLoadType);

  *aLoadType = mLoadType;
  return NS_OK;
}

NS_IMETHODIMP
nsDocShellLoadInfo::SetLoadType(nsDocShellInfoLoadType aLoadType)
{
  mLoadType = aLoadType;
  return NS_OK;
}

NS_IMETHODIMP
nsDocShellLoadInfo::GetSHEntry(nsISHEntry** aSHEntry)
{
  NS_ENSURE_ARG_POINTER(aSHEntry);

  *aSHEntry = mSHEntry;
  NS_IF_ADDREF(*aSHEntry);
  return NS_OK;
}

NS_IMETHODIMP
nsDocShellLoadInfo::SetSHEntry(nsISHEntry* aSHEntry)
{
  mSHEntry = aSHEntry;
  return NS_OK;
}

NS_IMETHODIMP
nsDocShellLoadInfo::GetTarget(char16_t** aTarget)
{
  NS_ENSURE_ARG_POINTER(aTarget);

  *aTarget = ToNewUnicode(mTarget);

  return NS_OK;
}

NS_IMETHODIMP
nsDocShellLoadInfo::SetTarget(const char16_t* aTarget)
{
  mTarget.Assign(aTarget);
  return NS_OK;
}

NS_IMETHODIMP
nsDocShellLoadInfo::GetPostDataStream(nsIInputStream** aResult)
{
  NS_ENSURE_ARG_POINTER(aResult);

  *aResult = mPostDataStream;

  NS_IF_ADDREF(*aResult);
  return NS_OK;
}

NS_IMETHODIMP
nsDocShellLoadInfo::SetPostDataStream(nsIInputStream* aStream)
{
  mPostDataStream = aStream;
  return NS_OK;
}

NS_IMETHODIMP
nsDocShellLoadInfo::GetHeadersStream(nsIInputStream** aHeadersStream)
{
  NS_ENSURE_ARG_POINTER(aHeadersStream);
  *aHeadersStream = mHeadersStream;
  NS_IF_ADDREF(*aHeadersStream);
  return NS_OK;
}

NS_IMETHODIMP
nsDocShellLoadInfo::SetHeadersStream(nsIInputStream* aHeadersStream)
{
  mHeadersStream = aHeadersStream;
  return NS_OK;
}

NS_IMETHODIMP
nsDocShellLoadInfo::GetSendReferrer(bool* aSendReferrer)
{
  NS_ENSURE_ARG_POINTER(aSendReferrer);

  *aSendReferrer = mSendReferrer;
  return NS_OK;
}

NS_IMETHODIMP
nsDocShellLoadInfo::SetSendReferrer(bool aSendReferrer)
{
  mSendReferrer = aSendReferrer;
  return NS_OK;
}

NS_IMETHODIMP
nsDocShellLoadInfo::GetReferrerPolicy(
    nsDocShellInfoReferrerPolicy* aReferrerPolicy)
{
  *aReferrerPolicy = mReferrerPolicy;
  return NS_OK;
}

NS_IMETHODIMP
nsDocShellLoadInfo::SetReferrerPolicy(
    nsDocShellInfoReferrerPolicy aReferrerPolicy)
{
  mReferrerPolicy = aReferrerPolicy;
  return NS_OK;
}

NS_IMETHODIMP
nsDocShellLoadInfo::GetIsSrcdocLoad(bool* aIsSrcdocLoad)
{
  *aIsSrcdocLoad = mIsSrcdocLoad;
  return NS_OK;
}

NS_IMETHODIMP
nsDocShellLoadInfo::GetSrcdocData(nsAString& aSrcdocData)
{
  aSrcdocData = mSrcdocData;
  return NS_OK;
}

NS_IMETHODIMP
nsDocShellLoadInfo::SetSrcdocData(const nsAString& aSrcdocData)
{
  mSrcdocData = aSrcdocData;
  mIsSrcdocLoad = true;
  return NS_OK;
}

NS_IMETHODIMP
nsDocShellLoadInfo::GetSourceDocShell(nsIDocShell** aSourceDocShell)
{
  MOZ_ASSERT(aSourceDocShell);
  nsCOMPtr<nsIDocShell> result = mSourceDocShell;
  result.forget(aSourceDocShell);
  return NS_OK;
}

NS_IMETHODIMP
nsDocShellLoadInfo::SetSourceDocShell(nsIDocShell* aSourceDocShell)
{
  mSourceDocShell = aSourceDocShell;
  return NS_OK;
}

NS_IMETHODIMP
nsDocShellLoadInfo::GetBaseURI(nsIURI** aBaseURI)
{
  NS_ENSURE_ARG_POINTER(aBaseURI);

  *aBaseURI = mBaseURI;
  NS_IF_ADDREF(*aBaseURI);
  return NS_OK;
}

NS_IMETHODIMP
nsDocShellLoadInfo::SetBaseURI(nsIURI* aBaseURI)
{
  mBaseURI = aBaseURI;
  return NS_OK;
}

/* static */ uint32_t
nsDocShellLoadInfo::ConvertDocShellLoadInfoToLoadType(
    nsDocShellInfoLoadType aDocShellLoadType)
{
  // 153 dropped the external and mixed content load types; external loads
  // carry LOAD_FLAGS_FROM_EXTERNAL instead (CopyToLoadState).
  switch (aDocShellLoadType) {
    case nsIDocShellLoadInfo::loadNormalReplace:
      return LOAD_NORMAL_REPLACE;
    case nsIDocShellLoadInfo::loadHistory:
      return LOAD_HISTORY;
    case nsIDocShellLoadInfo::loadNormalBypassCache:
      return LOAD_NORMAL_BYPASS_CACHE;
    case nsIDocShellLoadInfo::loadNormalBypassProxy:
      return LOAD_NORMAL_BYPASS_PROXY;
    case nsIDocShellLoadInfo::loadNormalBypassProxyAndCache:
      return LOAD_NORMAL_BYPASS_PROXY_AND_CACHE;
    case nsIDocShellLoadInfo::loadReloadNormal:
    case nsIDocShellLoadInfo::loadReloadMixedContent:
      return LOAD_RELOAD_NORMAL;
    case nsIDocShellLoadInfo::loadReloadCharsetChange:
      return LOAD_RELOAD_CHARSET_CHANGE;
    case nsIDocShellLoadInfo::loadReloadBypassCache:
      return LOAD_RELOAD_BYPASS_CACHE;
    case nsIDocShellLoadInfo::loadReloadBypassProxy:
      return LOAD_RELOAD_BYPASS_PROXY;
    case nsIDocShellLoadInfo::loadReloadBypassProxyAndCache:
      return LOAD_RELOAD_BYPASS_PROXY_AND_CACHE;
    case nsIDocShellLoadInfo::loadLink:
      return LOAD_LINK;
    case nsIDocShellLoadInfo::loadRefresh:
      return LOAD_REFRESH;
    case nsIDocShellLoadInfo::loadBypassHistory:
      return LOAD_BYPASS_HISTORY;
    case nsIDocShellLoadInfo::loadStopContent:
      return LOAD_STOP_CONTENT;
    case nsIDocShellLoadInfo::loadStopContentAndReplace:
      return LOAD_STOP_CONTENT_AND_REPLACE;
    case nsIDocShellLoadInfo::loadPushState:
      return LOAD_PUSHSTATE;
    case nsIDocShellLoadInfo::loadReplaceBypassCache:
      return LOAD_REPLACE_BYPASS_CACHE;
    default:
      return LOAD_NORMAL;
  }
}

static ReferrerPolicy ReferrerPolicyFrom52(uint32_t aPolicy)
{
  switch (aPolicy) {
    case nsIHttpChannel::REFERRER_POLICY_NO_REFERRER_WHEN_DOWNGRADE:
      return ReferrerPolicy::No_referrer_when_downgrade;
    case nsIHttpChannel::REFERRER_POLICY_NO_REFERRER:
      return ReferrerPolicy::No_referrer;
    case nsIHttpChannel::REFERRER_POLICY_ORIGIN:
      return ReferrerPolicy::Origin;
    case nsIHttpChannel::REFERRER_POLICY_ORIGIN_WHEN_XORIGIN:
      return ReferrerPolicy::Origin_when_cross_origin;
    case nsIHttpChannel::REFERRER_POLICY_UNSAFE_URL:
      return ReferrerPolicy::Unsafe_url;
    case nsIHttpChannel::REFERRER_POLICY_SAME_ORIGIN:
      return ReferrerPolicy::Same_origin;
    case nsIHttpChannel::REFERRER_POLICY_STRICT_ORIGIN:
      return ReferrerPolicy::Strict_origin;
    case nsIHttpChannel::REFERRER_POLICY_STRICT_ORIGIN_WHEN_XORIGIN:
      return ReferrerPolicy::Strict_origin_when_cross_origin;
    default:
      return ReferrerPolicy::_empty;
  }
}

/* static */ nsresult
nsDocShellLoadInfo::CopyToLoadState(nsIDocShellLoadInfo* aLoadInfo,
                                    nsDocShellLoadState* aLoadState)
{
  nsCOMPtr<nsISHEntry> shEntry;
  aLoadInfo->GetSHEntry(getter_AddRefs(shEntry));
  if (shEntry) {
    return NS_ERROR_NOT_IMPLEMENTED;
  }

  nsCOMPtr<nsIURI> referrer;
  aLoadInfo->GetReferrer(getter_AddRefs(referrer));
  uint32_t referrerPolicy = nsIHttpChannel::REFERRER_POLICY_DEFAULT;
  aLoadInfo->GetReferrerPolicy(&referrerPolicy);
  bool sendReferrer = true;
  aLoadInfo->GetSendReferrer(&sendReferrer);
  if (referrer || !sendReferrer) {
    nsCOMPtr<nsIReferrerInfo> referrerInfo = new ReferrerInfo(
        referrer, ReferrerPolicyFrom52(referrerPolicy), sendReferrer);
    aLoadState->SetReferrerInfo(referrerInfo);
  }

  nsCOMPtr<nsIURI> uri;
  aLoadInfo->GetOriginalURI(getter_AddRefs(uri));
  aLoadState->SetOriginalURI(uri);
  aLoadInfo->GetBaseURI(getter_AddRefs(uri));
  aLoadState->SetBaseURI(uri);

  bool flag = false;
  aLoadInfo->GetLoadReplace(&flag);
  aLoadState->SetLoadReplace(flag);

  nsDocShellInfoLoadType loadType = nsIDocShellLoadInfo::loadNormal;
  aLoadInfo->GetLoadType(&loadType);
  aLoadState->SetLoadType(ConvertDocShellLoadInfoToLoadType(loadType));
  if (loadType == nsIDocShellLoadInfo::loadNormalExternal) {
    aLoadState->SetLoadFlag(nsIWebNavigation153::LOAD_FLAGS_FROM_EXTERNAL);
  }

  nsCOMPtr<nsIPrincipal52> triggeringPrincipal52;
  aLoadInfo->GetTriggeringPrincipal(getter_AddRefs(triggeringPrincipal52));
  nsCOMPtr<nsIPrincipal> triggeringPrincipal =
      do_QueryInterface(triggeringPrincipal52);
  if (triggeringPrincipal) {
    aLoadState->SetTriggeringPrincipal(triggeringPrincipal);
  }
  aLoadInfo->GetInheritPrincipal(&flag);
  aLoadState->SetInheritPrincipal(flag);
  aLoadInfo->GetPrincipalIsExplicit(&flag);
  aLoadState->SetPrincipalIsExplicit(flag);

  nsString target;
  aLoadInfo->GetTarget(getter_Copies(target));
  aLoadState->SetTarget(target);

  nsCOMPtr<nsIInputStream> stream;
  aLoadInfo->GetPostDataStream(getter_AddRefs(stream));
  aLoadState->SetPostDataStream(stream);
  aLoadInfo->GetHeadersStream(getter_AddRefs(stream));
  aLoadState->SetHeadersStream(stream);

  aLoadInfo->GetIsSrcdocLoad(&flag);
  if (flag) {
    nsAutoString srcdoc;
    aLoadInfo->GetSrcdocData(srcdoc);
    aLoadState->SetSrcdocData(srcdoc);
  }

  nsCOMPtr<nsIDocShell> sourceDocShell;
  aLoadInfo->GetSourceDocShell(getter_AddRefs(sourceDocShell));
  nsCOMPtr<nsIDocShell153> source153 = do_QueryInterface(sourceDocShell);
  if (source153) {
    aLoadState->SetSourceBrowsingContext(source153->GetBrowsingContext());
  }
  return NS_OK;
}
