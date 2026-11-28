/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef nsIncrementalStreamLoader_h_
#define nsIncrementalStreamLoader_h_

#include "nsIThreadRetargetableStreamListener.h"
#include "nsIIncrementalStreamLoader.h"
#include "nsCOMPtr.h"
#include "mozilla/Atomics.h"
#include "mozilla/Vector.h"

class nsIRequest;

class nsIncrementalStreamLoader final
    : public nsIIncrementalStreamLoader,
      public nsIIncrementalStreamLoader153,
      public nsIThreadRetargetableStreamListener {
 public:
  NS_DECL_THREADSAFE_ISUPPORTS
  NS_DECL_NSIINCREMENTALSTREAMLOADER153
  NS_DECL_NSIREQUESTOBSERVER153
  NS_DECL_NSISTREAMLISTENER153
  NS_DECL_NSITHREADRETARGETABLESTREAMLISTENER153

  // nsIStreamListener (52); the context reaches the observer.
  NS_IMETHOD OnStartRequest(nsIRequest* aRequest,
                            nsISupports* aContext) override;
  NS_IMETHOD OnStopRequest(nsIRequest* aRequest, nsISupports* aContext,
                           nsresult aStatus) override;
  NS_IMETHOD OnDataAvailable(nsIRequest* aRequest, nsISupports* aContext,
                             nsIInputStream* aInputStream, uint64_t aOffset,
                             uint32_t aCount) override;

  nsIncrementalStreamLoader();

  static nsresult Create(REFNSIID aIID, void** aResult);

 protected:
  ~nsIncrementalStreamLoader() = default;

  static nsresult WriteSegmentFun(nsIInputStream*, void*, const char*, uint32_t,
                                  uint32_t, uint32_t*);

  // Utility method to free mData, if present, and update other state to
  // reflect that no data has been allocated.
  void ReleaseData();

  nsCOMPtr<nsIIncrementalStreamLoaderObserver> mObserver;
  // Set when the observer also implements the 153 interface (onStartRequest).
  nsCOMPtr<nsIIncrementalStreamLoaderObserver153> mObserver153;
  nsCOMPtr<nsISupports> mContext;  // the observer's context
  nsCOMPtr<nsIRequest> mRequest;

  // Buffer to accumulate incoming data. We preallocate if contentSize is
  // available.
  mozilla::Vector<uint8_t, 0> mData;

  // Number of bytes read, which may not match the number of bytes in mData at
  // all, as we incrementally remove from there.
  mozilla::Atomic<uint32_t, mozilla::MemoryOrdering::Relaxed> mBytesRead;
};

#endif  // nsIncrementalStreamLoader_h_
