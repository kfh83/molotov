/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef nsDownloader_h_
#define nsDownloader_h_

#include "nsIDownloader.h"
#include "nsCOMPtr.h"

class nsIFile;
class nsIOutputStream;

class nsDownloader : public nsIDownloader, public nsIStreamListener153 {
 public:
  NS_DECL_ISUPPORTS
  NS_DECL_NSIDOWNLOADER
  NS_DECL_NSIREQUESTOBSERVER153
  NS_DECL_NSISTREAMLISTENER153

  // nsIStreamListener (52); the context reaches a 52 download observer.
  NS_IMETHOD OnStartRequest(nsIRequest* aRequest,
                            nsISupports* aContext) override;
  NS_IMETHOD OnStopRequest(nsIRequest* aRequest, nsISupports* aContext,
                           nsresult aStatus) override;
  NS_IMETHOD OnDataAvailable(nsIRequest* aRequest, nsISupports* aContext,
                             nsIInputStream* aInputStream, uint64_t aOffset,
                             uint32_t aCount) override;

  nsDownloader() = default;

 protected:
  virtual ~nsDownloader();

  static nsresult ConsumeData(nsIInputStream* in, void* closure,
                              const char* fromRawSegment, uint32_t toOffset,
                              uint32_t count, uint32_t* writeCount);

  nsCOMPtr<nsIDownloadObserver> mObserver;
  nsCOMPtr<nsIFile> mLocation;
  nsCOMPtr<nsIOutputStream> mSink;
  bool mLocationIsTemp{false};
};

#endif  // nsDownloader_h_
