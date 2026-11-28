/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef nsViewSourceChannel_h_
#define nsViewSourceChannel_h_

#include "mozilla/net/NeckoChannelParams.h"
#include "nsCOMPtr.h"
#include "nsICachingChannel.h"
#include "nsIChannelEventSink.h"
#include "nsIFormPOSTActionChannel.h"
#include "nsIHttpChannel.h"
#include "mozilla/net/HttpChannel52.h"
#include "nsIHttpChannelInternal.h"
#include "nsIInterfaceRequestor.h"
#include "nsIStreamListener.h"
#include "nsIURI.h"
#include "nsIViewSourceChannel.h"
#include "nsIChildChannel.h"
#include "nsString.h"

class nsViewSourceChannel final : public nsIViewSourceChannel,
                                  public nsIViewSourceChannel153,
                                  public nsIStreamListener,
                                  public nsIStreamListener153,
                                  public nsIHttpChannel,
                                  public nsIHttpChannel153,
                                  public nsIHttpChannelInternal,
                                  public nsIHttpChannelInternal153,
                                  public nsICachingChannel,
                                  public nsICachingChannel153,
                                  public nsIFormPOSTActionChannel,
                                  public nsIChildChannel,
                                  public nsIChildChannel153,
                                  public nsIInterfaceRequestor,
                                  public nsIChannelEventSink,
                                  public nsIChannelEventSink153 {
 public:
  NS_DECL_ISUPPORTS
  NS_DECL_NSIREQUEST153
  NS_DECL_NSICHANNEL153
  // NS_DECL_NSICHANNEL_52_ADAPTER, through one of the two nsIChannel153 bases.
  NS_IMETHOD GetSecurityInfo(nsISupports** aSecurityInfo) override {
    return NS_ChannelGetSecurityInfo52(Channel153(), aSecurityInfo);
  }
  NS_IMETHOD GetLoadInfo(nsILoadInfo** aLoadInfo) override {
    NS_ENSURE_ARG_POINTER(aLoadInfo);
    nsCOMPtr<nsILoadInfo153> loadInfo;
    nsresult rv = Channel153()->GetLoadInfo(getter_AddRefs(loadInfo));
    *aLoadInfo = loadInfo.forget().take();
    return rv;
  }
  NS_IMETHOD SetLoadInfo(nsILoadInfo* aLoadInfo) override {
    return NS_ChannelSetLoadInfo52(Channel153(), aLoadInfo);
  }
  NS_IMETHOD Open2(nsIInputStream** aStream) override {
    return Channel153()->Open(aStream);
  }
  NS_IMETHOD AsyncOpen(nsIStreamListener* aListener,
                       nsISupports* aContext) override {
    return NS_ChannelAsyncOpen52(Channel153(), aListener, aContext);
  }
  NS_IMETHOD AsyncOpen2(nsIStreamListener* aListener) override {
    return NS_ChannelAsyncOpen52(Channel153(), aListener, nullptr);
  }
  nsIChannel153* Channel153() {
    return static_cast<nsIViewSourceChannel153*>(this);
  }
  NS_DECL_NSIIDENTCHANNEL
  NS_DECL_NSIVIEWSOURCECHANNEL153
  NS_DECL_NSISTREAMLISTENER153
  NS_DECL_NSIREQUESTOBSERVER153
  NS_DECL_NSISTREAMLISTENER_52_ADAPTER
  NS_DECL_NSIHTTPCHANNEL153
  NS_DECL_NSIHTTPCHANNEL_52_ADAPTER
  NS_DECL_NSICHILDCHANNEL153
  NS_DECL_NSICHILDCHANNEL_52_ADAPTER
  NS_DECL_NSIINTERFACEREQUESTOR
  NS_DECL_NSICHANNELEVENTSINK
  NS_FORWARD_SAFE_NSICACHEINFOCHANNEL153(mCacheInfoChannel)
  NS_DECL_NSICACHEINFOCHANNEL_52_ADAPTER
  NS_FORWARD_SAFE_NSICACHINGCHANNEL153(mCachingChannel)
  NS_DECL_NSICACHINGCHANNEL_52_ADAPTER
  NS_FORWARD_SAFE_NSIUPLOADCHANNEL(mUploadChannel)
  NS_FORWARD_SAFE_NSIFORMPOSTACTIONCHANNEL(mPostChannel)
  NS_FORWARD_SAFE_NSIHTTPCHANNELINTERNAL153(mHttpChannelInternal)
  NS_DECL_NSIHTTPCHANNELINTERNAL_52_ADAPTER

  // nsViewSourceChannel methods:
  nsViewSourceChannel() = default;

  [[nodiscard]] nsresult Init(nsIURI* uri, nsILoadInfo* aLoadInfo);

  [[nodiscard]] nsresult InitSrcdoc(nsIURI* aURI, nsIURI* aBaseURI,
                                    const nsAString& aSrcdoc,
                                    nsILoadInfo* aLoadInfo);

  // Updates or sets the result principal URI of the underlying channel's
  // loadinfo to be prefixed with the "view-source:" schema as:
  //
  // mChannel.loadInfo.resultPrincipalURI = "view-source:" +
  //    (mChannel.loadInfo.resultPrincipalURI | mChannel.orignalURI);
  nsresult UpdateLoadInfoResultPrincipalURI();

 protected:
  ~nsViewSourceChannel() = default;
  void ReleaseListeners();

  nsTArray<mozilla::net::PreferredAlternativeDataTypeParams> mEmptyArray;

  // Clones aURI and prefixes it with "view-source:" schema,
  nsresult BuildViewSourceURI(nsIURI* aURI, nsIURI** aResult);

  // Called to update the forwarding channel members after the `mInnerChannel`
  // field has been changed to reflect the new inner channel.
  void UpdateChannelInterfaces();

  nsCOMPtr<nsIInterfaceRequestor> mCallbacks;
  // The inner channel as created or reported by OnStartRequest; mChannel is
  // its 153 view, which the forwarding methods use.
  nsCOMPtr<nsIChannel> mInnerChannel;
  nsCOMPtr<nsIChannel153> mChannel;
  nsCOMPtr<nsIHttpChannel153> mHttpChannel;
  nsCOMPtr<nsIHttpChannelInternal153> mHttpChannelInternal;
  nsCOMPtr<nsICachingChannel153> mCachingChannel;
  nsCOMPtr<nsICacheInfoChannel153> mCacheInfoChannel;
  nsCOMPtr<nsIUploadChannel> mUploadChannel;
  nsCOMPtr<nsIFormPOSTActionChannel> mPostChannel;
  nsCOMPtr<nsIChildChannel153> mChildChannel;
  nsCOMPtr<nsIStreamListener153> mListener;
  nsCOMPtr<nsIURI> mOriginalURI;
  nsCOMPtr<nsIURI> mBaseURI;
  nsCString mContentType;
  bool mIsDocument{false};  // keeps track of the LOAD_DOCUMENT_URI flag
  bool mOpened{false};
  bool mIsSrcdocChannel{false};
};

#endif /* nsViewSourceChannel_h_ */
