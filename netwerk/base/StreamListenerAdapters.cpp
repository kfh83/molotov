/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "mozilla/net/StreamListenerAdapters.h"

#include "nsIChildChannel.h"
#include "nsIAsyncOutputStream.h"
#include "nsICacheInfoChannel.h"
#include "nsIEncodedChannel.h"
#include "nsIInputStream.h"
#include "nsISerialEventTarget.h"
#include "nsIThreadRetargetableRequest.h"
#include "nsISupportsPrimitives.h"
#include "nsSupportsPrimitives.h"
#include "nsITraceableChannel.h"
#include "nsITransportSecurityInfo.h"
#include "nsProxyRelease.h"
#include "nsTransportUtils.h"

#include "nsQueryObject.h"

namespace mozilla::net {
namespace {

// A script (52) listener seen through nsIStreamListener153. Script objects
// live on the main thread, so they are held through main-thread handles.
#define NS_STREAMLISTENER52TO153_IID                 \
  {0x3bdce6ef,                                       \
   0x32f1,                                           \
   0x4b4e,                                           \
   {0xb8, 0x83, 0xee, 0x00, 0x05, 0x8f, 0xe2, 0xdb}}

class StreamListener52To153 final : public nsIStreamListener153 {
 public:
  NS_INLINE_DECL_STATIC_IID(NS_STREAMLISTENER52TO153_IID)
  NS_DECL_THREADSAFE_ISUPPORTS
  NS_DECL_NSIREQUESTOBSERVER153
  NS_DECL_NSISTREAMLISTENER153

  StreamListener52To153(nsIStreamListener* aListener, nsISupports* aContext)
      : mListener(new nsMainThreadPtrHolder<nsIStreamListener>(
            "StreamListener52To153::mListener", aListener)),
        mContext(new nsMainThreadPtrHolder<nsISupports>(
            "StreamListener52To153::mContext", aContext)) {}

  nsIStreamListener* Inner() const { return mListener.get(); }

 private:
  ~StreamListener52To153() = default;

  nsMainThreadPtrHandle<nsIStreamListener> mListener;
  nsMainThreadPtrHandle<nsISupports> mContext;
};

NS_IMPL_ADDREF(StreamListener52To153)
NS_IMPL_RELEASE(StreamListener52To153)
NS_INTERFACE_MAP_BEGIN(StreamListener52To153)
  NS_INTERFACE_MAP_ENTRY(nsIStreamListener153)
  NS_INTERFACE_MAP_ENTRY(nsIRequestObserver153)
  NS_INTERFACE_MAP_ENTRY_CONCRETE(StreamListener52To153)
  NS_INTERFACE_MAP_ENTRY_AMBIGUOUS(nsISupports, nsIStreamListener153)
NS_INTERFACE_MAP_END

NS_IMETHODIMP
StreamListener52To153::OnStartRequest(nsIRequest* aRequest) {
  return mListener->OnStartRequest(aRequest, mContext);
}

NS_IMETHODIMP
StreamListener52To153::OnStopRequest(nsIRequest* aRequest, nsresult aStatus) {
  return mListener->OnStopRequest(aRequest, mContext, aStatus);
}

NS_IMETHODIMP
StreamListener52To153::OnDataAvailable(nsIRequest* aRequest,
                                       nsIInputStream* aStream,
                                       uint64_t aOffset, uint32_t aCount) {
  return mListener->OnDataAvailable(aRequest, mContext, aStream, aOffset,
                                    aCount);
}

#define NS_REQUESTOBSERVER52TO153_IID                \
  {0xd2efbb49,                                       \
   0xc7e2,                                           \
   0x48e8,                                           \
   {0xa0, 0xf3, 0xaf, 0xb3, 0x70, 0xe5, 0x9f, 0xa8}}

class RequestObserver52To153 final : public nsIRequestObserver153 {
 public:
  NS_INLINE_DECL_STATIC_IID(NS_REQUESTOBSERVER52TO153_IID)
  NS_DECL_THREADSAFE_ISUPPORTS
  NS_DECL_NSIREQUESTOBSERVER153

  RequestObserver52To153(nsIRequestObserver* aObserver, nsISupports* aContext)
      : mObserver(new nsMainThreadPtrHolder<nsIRequestObserver>(
            "RequestObserver52To153::mObserver", aObserver)),
        mContext(new nsMainThreadPtrHolder<nsISupports>(
            "RequestObserver52To153::mContext", aContext)) {}

  nsIRequestObserver* Inner() const { return mObserver.get(); }

 private:
  ~RequestObserver52To153() = default;

  nsMainThreadPtrHandle<nsIRequestObserver> mObserver;
  nsMainThreadPtrHandle<nsISupports> mContext;
};

NS_IMPL_ADDREF(RequestObserver52To153)
NS_IMPL_RELEASE(RequestObserver52To153)
NS_INTERFACE_MAP_BEGIN(RequestObserver52To153)
  NS_INTERFACE_MAP_ENTRY(nsIRequestObserver153)
  NS_INTERFACE_MAP_ENTRY_CONCRETE(RequestObserver52To153)
  NS_INTERFACE_MAP_ENTRY(nsISupports)
NS_INTERFACE_MAP_END

NS_IMETHODIMP
RequestObserver52To153::OnStartRequest(nsIRequest* aRequest) {
  return mObserver->OnStartRequest(aRequest, mContext);
}

NS_IMETHODIMP
RequestObserver52To153::OnStopRequest(nsIRequest* aRequest,
                                      nsresult aStatus) {
  return mObserver->OnStopRequest(aRequest, mContext, aStatus);
}

// A 153 listener that does not implement the 52 interface (a script listener
// written against the 153 names) seen through nsIStreamListener.
#define NS_STREAMLISTENER153TO52_IID                 \
  {0x0b5f8f1a,                                       \
   0x0e2f,                                           \
   0x4000,                                           \
   {0x8c, 0xae, 0x22, 0x79, 0x29, 0x3c, 0xba, 0x08}}

class StreamListener153To52 final : public nsIStreamListener {
 public:
  NS_INLINE_DECL_STATIC_IID(NS_STREAMLISTENER153TO52_IID)
  NS_DECL_THREADSAFE_ISUPPORTS
  NS_DECL_NSIREQUESTOBSERVER
  NS_DECL_NSISTREAMLISTENER

  explicit StreamListener153To52(nsIStreamListener153* aListener)
      : mListener(new nsMainThreadPtrHolder<nsIStreamListener153>(
            "StreamListener153To52::mListener", aListener)) {}

  nsIStreamListener153* Inner() const { return mListener.get(); }

 private:
  ~StreamListener153To52() = default;

  nsMainThreadPtrHandle<nsIStreamListener153> mListener;
};

NS_IMPL_ADDREF(StreamListener153To52)
NS_IMPL_RELEASE(StreamListener153To52)
NS_INTERFACE_MAP_BEGIN(StreamListener153To52)
  NS_INTERFACE_MAP_ENTRY(nsIStreamListener)
  NS_INTERFACE_MAP_ENTRY(nsIRequestObserver)
  NS_INTERFACE_MAP_ENTRY_CONCRETE(StreamListener153To52)
  NS_INTERFACE_MAP_ENTRY_AMBIGUOUS(nsISupports, nsIStreamListener)
NS_INTERFACE_MAP_END

NS_IMETHODIMP
StreamListener153To52::OnStartRequest(nsIRequest* aRequest, nsISupports*) {
  return mListener->OnStartRequest(aRequest);
}

NS_IMETHODIMP
StreamListener153To52::OnStopRequest(nsIRequest* aRequest, nsISupports*,
                                     nsresult aStatus) {
  return mListener->OnStopRequest(aRequest, aStatus);
}

NS_IMETHODIMP
StreamListener153To52::OnDataAvailable(nsIRequest* aRequest, nsISupports*,
                                       nsIInputStream* aStream,
                                       uint64_t aOffset, uint32_t aCount) {
  return mListener->OnDataAvailable(aRequest, aStream, aOffset, aCount);
}

#define NS_REQUESTOBSERVER153TO52_IID                \
  {0x03b1c1e0,                                       \
   0x896d,                                           \
   0x408d,                                           \
   {0x86, 0xd6, 0xde, 0xad, 0xab, 0x3c, 0xeb, 0xb0}}

class RequestObserver153To52 final : public nsIRequestObserver {
 public:
  NS_INLINE_DECL_STATIC_IID(NS_REQUESTOBSERVER153TO52_IID)
  NS_DECL_THREADSAFE_ISUPPORTS
  NS_DECL_NSIREQUESTOBSERVER

  explicit RequestObserver153To52(nsIRequestObserver153* aObserver)
      : mObserver(new nsMainThreadPtrHolder<nsIRequestObserver153>(
            "RequestObserver153To52::mObserver", aObserver)) {}

  nsIRequestObserver153* Inner() const { return mObserver.get(); }

 private:
  ~RequestObserver153To52() = default;

  nsMainThreadPtrHandle<nsIRequestObserver153> mObserver;
};

NS_IMPL_ADDREF(RequestObserver153To52)
NS_IMPL_RELEASE(RequestObserver153To52)
NS_INTERFACE_MAP_BEGIN(RequestObserver153To52)
  NS_INTERFACE_MAP_ENTRY(nsIRequestObserver)
  NS_INTERFACE_MAP_ENTRY_CONCRETE(RequestObserver153To52)
  NS_INTERFACE_MAP_ENTRY(nsISupports)
NS_INTERFACE_MAP_END

NS_IMETHODIMP
RequestObserver153To52::OnStartRequest(nsIRequest* aRequest, nsISupports*) {
  return mObserver->OnStartRequest(aRequest);
}

NS_IMETHODIMP
RequestObserver153To52::OnStopRequest(nsIRequest* aRequest, nsISupports*,
                                      nsresult aStatus) {
  return mObserver->OnStopRequest(aRequest, aStatus);
}

// A script (52) progress sink seen through nsIProgressEventSink153. 153
// socket status codes are translated to their 52 values; statuses 52 never
// had are dropped.
class ProgressEventSink52To153 final : public nsIProgressEventSink153 {
 public:
  NS_DECL_THREADSAFE_ISUPPORTS
  NS_DECL_NSIPROGRESSEVENTSINK153

  explicit ProgressEventSink52To153(nsIProgressEventSink* aSink)
      : mSink(new nsMainThreadPtrHolder<nsIProgressEventSink>(
            "ProgressEventSink52To153::mSink", aSink)) {}

 private:
  ~ProgressEventSink52To153() = default;

  nsMainThreadPtrHandle<nsIProgressEventSink> mSink;
};

NS_IMPL_ISUPPORTS(ProgressEventSink52To153, nsIProgressEventSink153)

NS_IMETHODIMP
ProgressEventSink52To153::OnProgress(nsIRequest* aRequest, int64_t aProgress,
                                     int64_t aProgressMax) {
  return mSink->OnProgress(aRequest, nullptr, aProgress, aProgressMax);
}

NS_IMETHODIMP
ProgressEventSink52To153::OnStatus(nsIRequest* aRequest, nsresult aStatus,
                                   const char16_t* aStatusArg) {
  nsresult status;
  if (!NS_NetStatusTo52(aStatus, &status)) {
    return NS_OK;
  }
  return mSink->OnStatus(aRequest, nullptr, status, aStatusArg);
}

}  // namespace
}  // namespace mozilla::net

using namespace mozilla::net;

already_AddRefed<nsIStreamListener153> NS_StreamListener153(
    nsIStreamListener* aListener, nsISupports* aContext) {
  if (!aListener) {
    return nullptr;
  }
  if (RefPtr<StreamListener153To52> wrapper = do_QueryObject(aListener)) {
    return do_AddRef(wrapper->Inner());
  }
  if (nsCOMPtr<nsIStreamListener153> listener = do_QueryInterface(aListener)) {
    return listener.forget();
  }
  return do_AddRef(new StreamListener52To153(aListener, aContext));
}

already_AddRefed<nsIRequestObserver153> NS_RequestObserver153(
    nsIRequestObserver* aObserver, nsISupports* aContext) {
  if (!aObserver) {
    return nullptr;
  }
  if (RefPtr<RequestObserver153To52> wrapper = do_QueryObject(aObserver)) {
    return do_AddRef(wrapper->Inner());
  }
  if (nsCOMPtr<nsIRequestObserver153> observer = do_QueryInterface(aObserver)) {
    return observer.forget();
  }
  // A 52 stream listener passed as an observer keeps its listener wrapper.
  if (nsCOMPtr<nsIStreamListener> listener = do_QueryInterface(aObserver)) {
    nsCOMPtr<nsIStreamListener153> wrapped =
        NS_StreamListener153(listener, aContext);
    return wrapped.forget();
  }
  return do_AddRef(new RequestObserver52To153(aObserver, aContext));
}

already_AddRefed<nsIStreamListener> NS_StreamListener52(
    nsIStreamListener153* aListener) {
  if (!aListener) {
    return nullptr;
  }
  if (RefPtr<StreamListener52To153> wrapper = do_QueryObject(aListener)) {
    return do_AddRef(wrapper->Inner());
  }
  if (nsCOMPtr<nsIStreamListener> listener = do_QueryInterface(aListener)) {
    return listener.forget();
  }
  return do_AddRef(new StreamListener153To52(aListener));
}

already_AddRefed<nsIRequestObserver> NS_RequestObserver52(
    nsIRequestObserver153* aObserver) {
  if (!aObserver) {
    return nullptr;
  }
  if (RefPtr<RequestObserver52To153> wrapper = do_QueryObject(aObserver)) {
    return do_AddRef(wrapper->Inner());
  }
  if (nsCOMPtr<nsIRequestObserver> observer = do_QueryInterface(aObserver)) {
    return observer.forget();
  }
  if (nsCOMPtr<nsIStreamListener153> listener = do_QueryInterface(aObserver)) {
    nsCOMPtr<nsIStreamListener> wrapped = NS_StreamListener52(listener);
    return wrapped.forget();
  }
  return do_AddRef(new RequestObserver153To52(aObserver));
}

already_AddRefed<nsIProgressEventSink153> NS_ProgressEventSink153(
    nsIProgressEventSink* aSink) {
  if (!aSink) {
    return nullptr;
  }
  if (nsCOMPtr<nsIProgressEventSink153> sink = do_QueryInterface(aSink)) {
    return sink.forget();
  }
  return do_AddRef(new ProgressEventSink52To153(aSink));
}

nsresult NS_AsyncOpen153(nsIChannel* aChannel,
                         nsIStreamListener153* aListener) {
  NS_ENSURE_ARG(aChannel);
  if (nsCOMPtr<nsIChannel153> channel = do_QueryInterface(aChannel)) {
    return channel->AsyncOpen(aListener);
  }
  nsCOMPtr<nsIStreamListener> listener = NS_StreamListener52(aListener);
  return aChannel->AsyncOpen(listener, nullptr);
}

nsresult NS_CancelWithReason(nsIRequest* aRequest, nsresult aStatus,
                             const nsACString& aReason) {
  NS_ENSURE_ARG(aRequest);
  if (nsCOMPtr<nsIRequest153> request = do_QueryInterface(aRequest)) {
    return request->CancelWithReason(aStatus, aReason);
  }
  return aRequest->Cancel(aStatus);
}

nsresult NS_ChannelAsyncOpen52(nsIChannel153* aChannel,
                               nsIStreamListener* aListener,
                               nsISupports* aContext) {
  NS_ENSURE_ARG(aListener);
  nsCOMPtr<nsIStreamListener153> listener =
      NS_StreamListener153(aListener, aContext);
  return aChannel->AsyncOpen(listener);
}

nsresult NS_ChannelGetSecurityInfo52(nsIChannel153* aChannel,
                                     nsISupports** aSecurityInfo) {
  NS_ENSURE_ARG_POINTER(aSecurityInfo);
  nsCOMPtr<nsITransportSecurityInfo> info;
  nsresult rv = aChannel->GetSecurityInfo(getter_AddRefs(info));
  nsCOMPtr<nsISupports> result = info;
  result.forget(aSecurityInfo);
  return rv;
}

nsresult NS_ChildChannelCompleteRedirectSetup52(nsIChildChannel153* aChannel,
                                                nsIStreamListener* aListener,
                                                nsISupports* aContext) {
  nsCOMPtr<nsIStreamListener153> listener =
      NS_StreamListener153(aListener, aContext);
  return aChannel->CompleteRedirectSetup(listener);
}

nsresult NS_EncodedChannelDoApplyContentConversions52(
    nsIEncodedChannel153* aChannel, nsIStreamListener* aNextListener,
    nsIStreamListener** aNewNextListener, nsISupports* aCtxt) {
  NS_ENSURE_ARG_POINTER(aNewNextListener);
  nsCOMPtr<nsIStreamListener153> next =
      NS_StreamListener153(aNextListener, aCtxt);
  nsCOMPtr<nsIStreamListener153> newNext;
  nsresult rv = aChannel->DoApplyContentConversions(
      next, getter_AddRefs(newNext), aCtxt);
  nsCOMPtr<nsIStreamListener> result = NS_StreamListener52(newNext);
  result.forget(aNewNextListener);
  return rv;
}

nsresult NS_TraceableChannelSetNewListener52(
    nsITraceableChannel153* aChannel, nsIStreamListener* aListener,
    nsIStreamListener** aOldListener) {
  NS_ENSURE_ARG(aListener);
  NS_ENSURE_ARG_POINTER(aOldListener);
  nsCOMPtr<nsIStreamListener153> listener = NS_StreamListener153(aListener);
  nsCOMPtr<nsIStreamListener153> old;
  nsresult rv =
      aChannel->SetNewListener(listener, false, getter_AddRefs(old));
  NS_ENSURE_SUCCESS(rv, rv);
  nsCOMPtr<nsIStreamListener> result = NS_StreamListener52(old);
  result.forget(aOldListener);
  return NS_OK;
}

nsresult NS_RetargetDeliveryTo52(nsIThreadRetargetableRequest153* aRequest,
                                 nsIEventTarget* aNewTarget) {
  nsCOMPtr<nsISerialEventTarget> target = do_QueryInterface(aNewTarget);
  NS_ENSURE_TRUE(target, NS_ERROR_NOT_IMPLEMENTED);
  return aRequest->RetargetDeliveryTo(target);
}

nsresult NS_CacheInfoChannelGetCacheKey52(nsICacheInfoChannel153* aChannel,
                                          nsISupports** aCacheKey) {
  NS_ENSURE_ARG_POINTER(aCacheKey);
  uint32_t key = 0;
  nsresult rv = aChannel->GetCacheKey(&key);
  NS_ENSURE_SUCCESS(rv, rv);
  RefPtr<nsSupportsPRUint32> container = new nsSupportsPRUint32();
  container->SetData(key);
  nsCOMPtr<nsISupports> result = do_QueryObject(container);
  result.forget(aCacheKey);
  return NS_OK;
}

nsresult NS_CacheInfoChannelSetCacheKey52(nsICacheInfoChannel153* aChannel,
                                          nsISupports* aCacheKey) {
  uint32_t key = 0;
  if (aCacheKey) {
    nsCOMPtr<nsISupportsPRUint32> container = do_QueryInterface(aCacheKey);
    NS_ENSURE_TRUE(container, NS_ERROR_INVALID_ARG);
    nsresult rv = container->GetData(&key);
    NS_ENSURE_SUCCESS(rv, rv);
  }
  return aChannel->SetCacheKey(key);
}

nsresult NS_CacheInfoChannelOpenAlternativeOutputStream52(
    nsICacheInfoChannel153* aChannel, const nsACString& aType,
    nsIOutputStream** aStream) {
  NS_ENSURE_ARG_POINTER(aStream);
  nsCOMPtr<nsIAsyncOutputStream> stream;
  nsresult rv =
      aChannel->OpenAlternativeOutputStream(aType, -1, getter_AddRefs(stream));
  NS_ENSURE_SUCCESS(rv, rv);
  nsCOMPtr<nsIOutputStream> result = stream;
  result.forget(aStream);
  return NS_OK;
}

nsresult NS_ChannelSetLoadInfo52(nsIChannel153* aChannel,
                                 nsILoadInfo* aLoadInfo) {
  nsCOMPtr<nsILoadInfo153> loadInfo = do_QueryInterface(aLoadInfo);
  NS_ENSURE_TRUE(loadInfo || !aLoadInfo, NS_ERROR_INVALID_ARG);
  return aChannel->SetLoadInfo(loadInfo);
}

void NS_ChannelEnforceSecurity52(nsIChannel153* aChannel) {
  nsCOMPtr<nsILoadInfo153> loadInfo;
  if (NS_SUCCEEDED(aChannel->GetLoadInfo(getter_AddRefs(loadInfo))) &&
      loadInfo) {
    loadInfo->SetEnforceSecurity(true);
  }
}
