/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef nsHttpActivityDistributor_h_
#define nsHttpActivityDistributor_h_

#include "nsIHttpActivityObserver.h"
#include "nsTArray.h"
#include "nsProxyRelease.h"
#include "mozilla/Atomics.h"
#include "mozilla/Mutex.h"

namespace mozilla {
namespace net {

class nsHttpActivityDistributor : public nsIHttpActivityDistributor,
                                  public nsIHttpActivityDistributor153 {
 public:
  // An observer registered through either twin; mIdentity is its canonical
  // nsISupports, so either registration form removes it.
  struct Observer {
    nsMainThreadPtrHandle<nsISupports> mIdentity;
    nsMainThreadPtrHandle<nsIHttpActivityObserver> m52;
    nsMainThreadPtrHandle<nsIHttpActivityObserver153> m153;
    bool operator==(const Observer& aOther) const {
      return mIdentity == aOther.mIdentity;
    }
  };
  using ObserverArray = nsTArray<Observer>;
  NS_DECL_THREADSAFE_ISUPPORTS
  NS_DECL_NSIHTTPACTIVITYDISTRIBUTOR
  NS_DECL_NSIHTTPACTIVITYOBSERVER153
  NS_DECL_NSIHTTPACTIVITYDISTRIBUTOR153

  nsHttpActivityDistributor() = default;

 protected:
  virtual ~nsHttpActivityDistributor() = default;

  nsresult AddObserverEntry(Observer&& aObserver);
  nsresult RemoveObserverEntry(nsISupports* aObserver);

  ObserverArray mObservers MOZ_GUARDED_BY(mLock);
  Mutex mLock{"nsHttpActivityDistributor.mLock"};
  Atomic<bool, Relaxed> mActivated{false};
  Atomic<bool, Relaxed> mObserveProxyResponse{false};
  Atomic<bool, Relaxed> mObserveConnection{false};
};

}  // namespace net
}  // namespace mozilla

#endif  // nsHttpActivityDistributor_h_
