/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef nsBrowserStatusFilter_h_
#define nsBrowserStatusFilter_h_

#include "nsIWebProgressListener.h"
#include "nsIWebProgressListener2.h"
#include "nsIWebProgress.h"
#include "nsWeakReference.h"
#include "nsCycleCollectionParticipant.h"
#include "nsITimer.h"
#include "nsCOMPtr.h"
#include "nsString.h"

//-----------------------------------------------------------------------------
// nsBrowserStatusFilter - a web progress listener implementation designed to
// sit between nsDocLoader and nsBrowserStatusHandler to filter out and limit
// the frequency of certain events to improve page load performance.
//-----------------------------------------------------------------------------

// The filter implements both the 52 nsIWebProgressListener2 and the derived
// nsIWebProgressListener2153, so it has two nsIWebProgressListener
// subobjects; QueryInterface hands out the 52 one for nsIWebProgressListener.
class nsBrowserStatusFilter : public nsIWebProgress153,
                              public nsIWebProgressListener2,
                              public nsIWebProgressListener2153,
                              public nsSupportsWeakReference {
 public:
  explicit nsBrowserStatusFilter(bool aDisableStateChangeFilters = false);

  NS_DECL_CYCLE_COLLECTING_ISUPPORTS
  NS_DECL_CYCLE_COLLECTION_CLASS_AMBIGUOUS(nsBrowserStatusFilter,
                                           nsIWebProgress)
  NS_DECL_NSIWEBPROGRESS
  NS_DECL_NSIWEBPROGRESS153
  NS_DECL_NSIWEBPROGRESSLISTENER
  NS_DECL_NSIWEBPROGRESSLISTENER153
  NS_DECL_NSIWEBPROGRESSLISTENER2
  // nsIWebProgressListener2153 (onProgressChange64 is shared with the 52 twin)
  NS_IMETHOD OnRefreshAttempted(nsIWebProgress* aWebProgress,
                                nsIURI* aRefreshURI, uint32_t aMillis,
                                bool aSameURI, bool* _retval) override;

 protected:
  virtual ~nsBrowserStatusFilter();

 private:
  nsresult StartDelayTimer();
  void CallDelayedProgressListeners();
  void MaybeSendProgress();
  void MaybeSendStatus();
  void ResetMembers();
  bool DelayInEffect() { return mDelayedStatus || mDelayedProgress; }

  static void TimeoutHandler(nsITimer* aTimer, void* aClosure);

 private:
  nsCOMPtr<nsIWebProgressListener> mListener;
  nsCOMPtr<nsIEventTarget> mTarget;
  nsCOMPtr<nsITimer> mTimer;

  // 52 listeners (no nsIWebProgressListener153) get the tracking-content bits
  // of content blocking events folded into onSecurityChange, as 52 reported
  // them: the last security state plus the bits seen for the current
  // top-level document.
  uint32_t mSecurityState = 0;
  uint32_t mLegacyTrackingState = 0;

  // delayed values
  nsString mStatusMsg;
  int64_t mCurProgress;
  int64_t mMaxProgress;

  nsString mCurrentStatusMsg;
  int32_t mCurrentPercentage;
  bool mStatusIsDirty;
  bool mIsLoadingDocument;

  // indicates whether a timeout is pending
  bool mDelayedStatus;
  bool mDelayedProgress;

  // If set to `true`, performs no filtering on StateChange notifications.
  bool mDisableStateChangeFilters;
};

#define NS_BROWSERSTATUSFILTER_CONTRACTID \
  "@mozilla.org/appshell/component/browser-status-filter;1"
#define NS_BROWSERSTATUSFILTER_CID            \
  {/* 6356aa16-7916-4215-a825-cbc2692ca87a */ \
   0x6356aa16,                                \
   0x7916,                                    \
   0x4215,                                    \
   {0xa8, 0x25, 0xcb, 0xc2, 0x69, 0x2c, 0xa8, 0x7a}}

#endif  // !nsBrowserStatusFilter_h_
