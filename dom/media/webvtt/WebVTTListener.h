/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef mozilla_dom_WebVTTLoadListener_h
#define mozilla_dom_WebVTTLoadListener_h

#include "nsCOMPtr.h"
#include "nsCycleCollectionParticipant.h"
#include "nsIChannelEventSink.h"
#include "nsIInterfaceRequestor.h"
#include "nsIStreamListener.h"
#include "nsIWebVTTListener.h"

class nsIWebVTTParserWrapper153;

namespace mozilla::dom {

class HTMLTrackElement;

class WebVTTListener final : public nsIWebVTTListener,
                             public nsIStreamListener153,
                             public nsIStreamListener,
                             public nsIChannelEventSink,
                             public nsIInterfaceRequestor {
  NS_DECL_CYCLE_COLLECTING_ISUPPORTS_FINAL
  NS_DECL_NSIWEBVTTLISTENER
  NS_DECL_NSIREQUESTOBSERVER153
  NS_DECL_NSISTREAMLISTENER153
  NS_DECL_NSISTREAMLISTENER_52_ADAPTER
  NS_DECL_NSICHANNELEVENTSINK
  NS_DECL_NSIINTERFACEREQUESTOR

  NS_DECL_CYCLE_COLLECTION_CLASS_AMBIGUOUS(WebVTTListener, nsIStreamListener153)

 public:
  explicit WebVTTListener(HTMLTrackElement* aElement);

  /**
   * Loads the WebVTTListener. Must call this in order for the listener to be
   * ready to parse data that is passed to it.
   */
  nsresult LoadResource();

  /**
   * When this listener is not going to be used anymore, its owner should take
   * a responsibility to call `Cancel()` to prevent this listener making any
   * changes for the track element.
   */
  bool IsCanceled() const;
  void Cancel();

 private:
  ~WebVTTListener();

  // List of error codes returned from the WebVTT parser that we care about.
  enum ErrorCodes { BadSignature = 0 };
  static nsresult ParseChunk(nsIInputStream* aInStream, void* aClosure,
                             const char* aFromSegment, uint32_t aToOffset,
                             uint32_t aCount, uint32_t* aWriteCount);

  RefPtr<HTMLTrackElement> mElement;
  nsCOMPtr<nsIWebVTTParserWrapper153> mParserWrapper;
  nsresult mParserWrapperError;
  bool mCancel = false;
};

}  // namespace mozilla::dom

#endif  // mozilla_dom_WebVTTListener_h
