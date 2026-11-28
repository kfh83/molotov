/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef nsLoadGroup_h_
#define nsLoadGroup_h_

#include "nsILoadGroup.h"
#include "nsILoadGroupChild.h"
#include "nsIObserver.h"
#include "nsCOMPtr.h"
#include "nsWeakReference.h"
#include "nsISupportsPriority.h"
#include "nsPILoadGroupInternal.h"
#include "nsTHashSet.h"
#include "mozilla/TimeStamp.h"

class nsIRequestContext153;
class nsIRequestContextService153;
class nsIRequestObserver;
class nsIRequestObserver153;
class nsITimedChannel;

namespace mozilla {
namespace net {

class nsLoadGroup : public nsILoadGroup,
                    public nsILoadGroup153,
                    public nsILoadGroupChild,
                    public nsIObserver,
                    public nsPILoadGroupInternal,
                    public nsISupportsPriority,
                    public nsSupportsWeakReference {
 public:
  NS_DECL_ISUPPORTS

  ////////////////////////////////////////////////////////////////////////////
  // nsIRequest methods:
  NS_DECL_NSIREQUEST153

  ////////////////////////////////////////////////////////////////////////////
  // nsILoadGroup methods:
  NS_DECL_NSILOADGROUP153

  // The nsILoadGroup members that differ from nsILoadGroup153.
  NS_IMETHOD GetGroupObserver(nsIRequestObserver** aGroupObserver) override;
  NS_IMETHOD SetGroupObserver(nsIRequestObserver* aGroupObserver) override;
  NS_IMETHOD GetRequestContextID(nsID* aRequestContextID) override;
  NS_IMETHOD GetUserAgentOverrideCache(
      nsACString& aUserAgentOverrideCache) override;
  NS_IMETHOD SetUserAgentOverrideCache(
      const nsACString& aUserAgentOverrideCache) override;

  ////////////////////////////////////////////////////////////////////////////
  // nsILoadGroupChild methods:
  NS_DECL_NSILOADGROUPCHILD

  ////////////////////////////////////////////////////////////////////////////
  // nsISupportsPriority methods:
  NS_DECL_NSISUPPORTSPRIORITY

  ////////////////////////////////////////////////////////////////////////////
  // nsPILoadGroupInternal methods:
  NS_DECL_NSPILOADGROUPINTERNAL

  ////////////////////////////////////////////////////////////////////////////
  // nsIObserver methods:
  NS_DECL_NSIOBSERVER

  ////////////////////////////////////////////////////////////////////////////
  // nsLoadGroup methods:

  nsLoadGroup();

  nsresult Init();
  nsresult InitWithRequestContextId(const uint64_t& aRequestContextId);

  void SetGroupObserver(nsIRequestObserver153* aObserver,
                        bool aIncludeBackgroundRequests);

  /**
   * Flags inherited from the default request in the load group onto other loads
   * added to the load group.
   *
   * NOTE(emilio): If modifying these, be aware that we allow these flags to be
   * effectively set from the content process on a document navigation, and
   * thus nothing security-critical should be allowed here.
   */
  static constexpr nsLoadFlags kInheritedLoadFlags =
      LOAD_BACKGROUND | LOAD_BYPASS_CACHE | LOAD_FROM_CACHE | VALIDATE_ALWAYS |
      VALIDATE_ONCE_PER_SESSION | VALIDATE_NEVER;

 protected:
  virtual ~nsLoadGroup();

  nsresult MergeLoadFlags(nsIRequest* aRequest, nsLoadFlags& flags);
  nsresult MergeDefaultLoadFlags(nsIRequest* aRequest, nsLoadFlags& flags);

 private:
  void TelemetryReport();
  void TelemetryReportChannel(nsITimedChannel* timedChannel,
                              bool defaultRequest);

  nsresult RemoveRequestFromHashtable(nsIRequest* aRequest, nsresult aStatus);
  nsresult NotifyRemovalObservers(nsIRequest* aRequest, nsresult aStatus);

  // The group observer through the 153 interface; a 52 observer is wrapped.
  already_AddRefed<nsIRequestObserver153> GetObserver153();

 protected:
  uint32_t mForegroundCount{0};
  uint32_t mLoadFlags{LOAD_NORMAL};
  uint32_t mDefaultLoadFlags{0};
  int32_t mPriority{PRIORITY_NORMAL};

  nsCOMPtr<nsILoadGroup> mLoadGroup;  // load groups can contain load groups
  nsCOMPtr<nsIInterfaceRequestor> mCallbacks;
  nsCOMPtr<nsIRequestContext153> mRequestContext;
  nsCOMPtr<nsIRequestContextService153> mRequestContextService;

  nsCOMPtr<nsIRequest> mDefaultLoadRequest;
  nsTHashSet<RefPtr<nsIRequest>> mRequests;

  // Weak reference to the group observer; mObserverIs52 when it was set
  // through the 52 nsILoadGroup and only implements nsIRequestObserver.
  nsWeakPtr mObserver;
  bool mObserverIs52{false};
  nsWeakPtr mParentLoadGroup;

  nsCString mUserAgentOverrideCache;

  nsresult mStatus{NS_OK};
  nsresult mDefaultStatus{NS_OK};
  bool mIsCanceling{false};
  bool mDefaultLoadIsTimed{false};
  bool mBrowsingContextDiscarded{false};
  bool mExternalRequestContext{false};
  bool mNotifyObserverAboutBackgroundRequests{false};

  // size of requests with keepalive flag for this load group
  uint64_t mPendingKeepaliveRequestSize{0};

  /* Telemetry */
  mozilla::TimeStamp mDefaultRequestCreationTime;
  uint32_t mTimedRequests{0};
  uint32_t mCachedRequests{0};
  uint64_t mPageSize{0};
  uint64_t mTotalSubresourcesSize{0};
};

}  // namespace net
}  // namespace mozilla

#endif  // nsLoadGroup_h_
