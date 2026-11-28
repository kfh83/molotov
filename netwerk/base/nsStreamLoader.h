/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef nsStreamLoader_h_
#define nsStreamLoader_h_

#include "nsIThreadRetargetableStreamListener.h"
#include "nsIStreamLoader.h"
#include "nsCOMPtr.h"
#include "mozilla/Atomics.h"
#include "mozilla/Vector.h"

class nsIRequest;

namespace mozilla {
namespace net {

class nsStreamLoader final : public nsIStreamLoader,
                             public nsIStreamLoader153,
                             public nsIThreadRetargetableStreamListener {
 public:
  NS_DECL_THREADSAFE_ISUPPORTS
  NS_DECL_NSISTREAMLOADER153
  NS_DECL_NSIREQUESTOBSERVER153
  NS_DECL_NSISTREAMLISTENER153
  NS_DECL_NSITHREADRETARGETABLESTREAMLISTENER153

  // nsIStreamLoader (52); the context reaches onStreamComplete.
  NS_IMETHOD Init(nsIStreamLoaderObserver* aStreamObserver,
                  nsIRequestObserver* aRequestObserver) override;
  NS_IMETHOD OnStartRequest(nsIRequest* aRequest,
                            nsISupports* aContext) override;
  NS_IMETHOD OnStopRequest(nsIRequest* aRequest, nsISupports* aContext,
                           nsresult aStatus) override;
  NS_IMETHOD OnDataAvailable(nsIRequest* aRequest, nsISupports* aContext,
                             nsIInputStream* aInputStream, uint64_t aOffset,
                             uint32_t aCount) override;

  nsStreamLoader();

  static nsresult Create(REFNSIID aIID, void** aResult);

 protected:
  ~nsStreamLoader() = default;

  static nsresult WriteSegmentFun(nsIInputStream*, void*, const char*, uint32_t,
                                  uint32_t, uint32_t*);

  // Utility method to free mData, if present, and update other state to
  // reflect that no data has been allocated.
  void ReleaseData();

  nsCOMPtr<nsIStreamLoaderObserver> mObserver;
  nsCOMPtr<nsISupports> mContext;  // the observer's context
  nsCOMPtr<nsIRequest> mRequest;
  nsCOMPtr<nsIRequestObserver153> mRequestObserver;
  nsCOMPtr<nsIRequestObserver> mRequestObserver52;

  mozilla::Atomic<uint32_t, mozilla::MemoryOrdering::Relaxed> mBytesRead;

  // Buffer to accumulate incoming data. We preallocate if contentSize is
  // available.
  mozilla::Vector<uint8_t, 0> mData;
};

}  // namespace net
}  // namespace mozilla

#endif  // nsStreamLoader_h_
