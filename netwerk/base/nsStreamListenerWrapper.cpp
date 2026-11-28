/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "nsStreamListenerWrapper.h"
#ifdef DEBUG
#  include "MainThreadUtils.h"
#endif

namespace mozilla {
namespace net {

NS_IMPL_ISUPPORTS(nsStreamListenerWrapper, nsIStreamListener,
                  nsIStreamListener153, nsIRequestObserver,
                  nsIRequestObserver153, nsIMultiPartChannelListener,
                  nsIThreadRetargetableStreamListener,
                  nsIThreadRetargetableStreamListener153)

NS_IMETHODIMP
nsStreamListenerWrapper::OnAfterLastPart(nsresult aStatus) {
  if (nsCOMPtr<nsIMultiPartChannelListener> listener =
          do_QueryInterface(mListener)) {
    nsresult rv = NS_OK;
    if (nsCOMPtr<nsIMultiPartChannelListener> listener =
            do_QueryInterface(mListener)) {
      rv = listener->OnAfterLastPart(aStatus);
    }
    mListener = nullptr;
    return rv;
  }
  return NS_OK;
}

NS_IMETHODIMP
nsStreamListenerWrapper::CheckListenerChain() {
  NS_ASSERTION(NS_IsMainThread(), "Should be on main thread!");
  nsresult rv = NS_OK;
  nsCOMPtr<nsIThreadRetargetableStreamListener153> retargetableListener =
      do_QueryInterface(mListener, &rv);
  if (retargetableListener) {
    rv = retargetableListener->CheckListenerChain();
  }
  return rv;
}

NS_IMETHODIMP
nsStreamListenerWrapper::OnDataFinished(nsresult aStatus) {
  nsCOMPtr<nsIThreadRetargetableStreamListener153> retargetableListener =
      do_QueryInterface(mListener);
  if (retargetableListener) {
    return retargetableListener->OnDataFinished(aStatus);
  }

  return NS_OK;
}
}  // namespace net
}  // namespace mozilla
