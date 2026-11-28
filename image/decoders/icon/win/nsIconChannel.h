/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef mozilla_image_encoders_icon_win_nsIconChannel_h
#define mozilla_image_encoders_icon_win_nsIconChannel_h

#include "mozilla/MozPromise.h"

#include "nsCOMPtr.h"
#include "nsString.h"
#include "nsIChannel.h"
#include "nsILoadGroup.h"
#include "nsILoadInfo.h"
#include "nsIInterfaceRequestor.h"
#include "nsIInterfaceRequestorUtils.h"
#include "nsIURI.h"
#include "nsIInputStreamPump.h"
#include "nsIStreamListener.h"

namespace mozilla::ipc {
class ByteBuf;
}

class nsIconChannel final : public nsIChannel,
                            public nsIChannel153,
                            public nsIStreamListener,
                            public nsIStreamListener153 {
 public:
  using ByteBufPromise =
      mozilla::MozPromise<mozilla::ipc::ByteBuf, nsresult, true>;

  NS_DECL_THREADSAFE_ISUPPORTS
  NS_DECL_NSIREQUEST153
  NS_DECL_NSICHANNEL153
  NS_DECL_NSICHANNEL_52_ADAPTER
  NS_DECL_NSIREQUESTOBSERVER153
  NS_DECL_NSISTREAMLISTENER153
  NS_DECL_NSISTREAMLISTENER_52_ADAPTER

  nsIconChannel();

  nsresult Init(nsIURI* uri, nsILoadInfo* aLoadInfo);

  /// Obtains an icon in Windows ICO format as a ByteBuf instead
  /// of a channel. For use with IPC.
  static RefPtr<ByteBufPromise> GetIconAsync(nsIURI* aURI);

 private:
  ~nsIconChannel();

  nsresult StartAsyncOpen();

  nsCOMPtr<nsIURI> mUrl;
  nsCOMPtr<nsIURI> mOriginalURI;
  nsCOMPtr<nsILoadGroup> mLoadGroup;
  nsCOMPtr<nsIInterfaceRequestor> mCallbacks;
  nsCOMPtr<nsISupports> mOwner;
  nsCOMPtr<nsILoadInfo153> mLoadInfo;
  RefPtr<mozilla::dom::ParentProcessChannelHandle> mParentProcessChannelHandle;

  nsCOMPtr<nsIInputStreamPump153> mPump;
  nsCOMPtr<nsIStreamListener153> mListener;

  bool mCanceled = false;
};

#endif  // mozilla_image_encoders_icon_win_nsIconChannel_h
