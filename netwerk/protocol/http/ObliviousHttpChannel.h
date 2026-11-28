/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef mozilla_net_ObliviousHttpChannel_h
#define mozilla_net_ObliviousHttpChannel_h

#include "mozilla/net/HttpChannel52.h"
#include "nsIBinaryHttp.h"
#include "nsIHttpChannel.h"
#include "nsIHttpChannelInternal.h"
#include "nsIObliviousHttp.h"
#include "nsIObliviousHttpChannel.h"
#include "nsIStreamListener.h"
#include "nsITimedChannel.h"
#include "nsIUploadChannel2.h"
#include "nsTHashMap.h"

namespace mozilla::net {

class ObliviousHttpChannel final : public nsIObliviousHttpChannel,
                                   public nsIHttpChannel153,
                                   public nsIHttpChannelInternal,
                                   public nsIHttpChannelInternal153,
                                   public nsIStreamListener,
                                   public nsIStreamListener153,
                                   public nsIUploadChannel2,
                                   public nsIUploadChannel2153,
                                   public nsITimedChannel,
                                   public nsITimedChannel153 {
 public:
  NS_DECL_THREADSAFE_ISUPPORTS
  NS_DECL_NSICHANNEL153
  NS_DECL_NSICHANNEL_52_ADAPTER
  NS_DECL_NSIHTTPCHANNEL153
  NS_DECL_NSIHTTPCHANNEL_52_ADAPTER
  NS_DECL_NSIOBLIVIOUSHTTPCHANNEL
  NS_DECL_NSIREQUESTOBSERVER153
  NS_DECL_NSISTREAMLISTENER153
  NS_DECL_NSISTREAMLISTENER_52_ADAPTER
  NS_DECL_NSIUPLOADCHANNEL2153
  NS_DECL_NSIUPLOADCHANNEL2_52_ADAPTER
  NS_DECL_NSITIMEDCHANNEL_52_ADAPTER
  NS_DECL_NSIHTTPCHANNELINTERNAL_52_ADAPTER

  ObliviousHttpChannel(nsIURI* targetURI,
                       const nsTArray<uint8_t>& encodedConfig,
                       nsIHttpChannel* innerChannel);

  NS_FORWARD_SAFE_NSIREQUEST153(mInnerChannel)
  NS_FORWARD_SAFE_NSIIDENTCHANNEL(mInnerChannel)
  NS_FORWARD_SAFE_NSIHTTPCHANNELINTERNAL153(mInnerChannelInternal)
  NS_FORWARD_SAFE_NSITIMEDCHANNEL153(mInnerChannelTimed)

 protected:
  ~ObliviousHttpChannel();

  nsresult ProcessOnStopRequest();
  void EmitOnDataAvailable(nsIStreamListener153*);

  nsCOMPtr<nsIURI> mTargetURI;
  nsTArray<uint8_t> mEncodedConfig;

  nsCString mMethod{"GET"_ns};
  nsCString mContentType;
  nsTHashMap<nsCStringHashKey, nsCString> mHeaders;
  nsTArray<uint8_t> mContent;

  nsCOMPtr<nsIHttpChannel153> mInnerChannel;
  nsCOMPtr<nsIHttpChannelInternal153> mInnerChannelInternal;
  nsCOMPtr<nsITimedChannel153> mInnerChannelTimed;
  nsCOMPtr<nsIObliviousHttpClientRequest> mEncapsulatedRequest;
  nsTArray<uint8_t> mRawResponse;
  nsCOMPtr<nsIBinaryHttpResponse> mBinaryHttpResponse;
  nsCOMPtr<nsIStreamListener153> mStreamListener;
};

}  // namespace mozilla::net

#endif  // mozilla_net_ObliviousHttpChannel_h
