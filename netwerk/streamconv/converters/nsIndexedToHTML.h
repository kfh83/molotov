/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef _nsindexedtohtml_h_
#define _nsindexedtohtml_h_

#include "nsCOMPtr.h"
#include "nsIThreadRetargetableStreamListener.h"
#include "mozilla/net/StreamListenerAdapters.h"
#include "nsString.h"
#include "nsIStreamConverter.h"
#include "nsIDirIndexListener.h"

#define NS_NSINDEXEDTOHTMLCONVERTER_CID \
  {0xcf0f71fd, 0xfafd, 0x4e2b, {0x9f, 0xdc, 0x13, 0x4d, 0x97, 0x2e, 0x16, 0xe2}}

class nsIStringBundle;
class nsITextToSubURI153;

class nsIndexedToHTML : public nsIStreamConverter153,
                        public nsIStreamConverter,
                        public nsIThreadRetargetableStreamListener,
                        public nsIDirIndexListener153,
                        public nsIDirIndexListener {
 public:
  NS_DECL_ISUPPORTS
  NS_DECL_NSISTREAMCONVERTER153
  NS_DECL_NSISTREAMCONVERTER_52_ADAPTER
  NS_DECL_NSIREQUESTOBSERVER153
  NS_DECL_NSISTREAMLISTENER153
  NS_DECL_NSISTREAMLISTENER_52_ADAPTER
  NS_DECL_NSITHREADRETARGETABLESTREAMLISTENER153
  NS_DECL_NSIDIRINDEXLISTENER153
  NS_DECL_NSIDIRINDEXLISTENER

  nsIndexedToHTML() = default;

  nsresult Init(nsIStreamListener153* aListener);

  static nsresult Create(REFNSIID aIID, void** aResult);

 protected:
  void FormatSizeString(int64_t inSize, nsCString& outSizeString);
  nsresult SendToListener(nsIRequest* aRequest, const nsACString& aBuffer);
  // Helper to properly implement OnStartRequest
  nsresult DoOnStartRequest(nsIRequest* request, nsCString& aBuffer);

 protected:
  nsCOMPtr<nsIDirIndexParser153> mParser;
  nsCOMPtr<nsIStreamListener153> mListener;  // final listener (consumer)

  nsCOMPtr<nsIStringBundle> mBundle;

  nsCOMPtr<nsITextToSubURI153> mTextToSubURI;

 private:
  // Expecting absolute locations, given by 201 lines.
  bool mExpectAbsLoc{false};

  virtual ~nsIndexedToHTML() = default;
};

#endif
