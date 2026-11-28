/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef NSDIRINDEX_H_
#define NSDIRINDEX_H_

#include "nsString.h"
#include "nsCOMPtr.h"
#include "nsIDirIndexListener.h"
#include "mozilla/RefPtr.h"

class nsIDirIndex;

/* CID: {a0d6ad32-1dd1-11b2-aa55-a40187b54036} */

class nsDirIndexParser : public nsIDirIndexParser153,
                         public nsIDirIndexParser {
 private:
  virtual ~nsDirIndexParser() = default;

  nsDirIndexParser() = default;
  void Init();

 public:
  NS_DECL_ISUPPORTS
  NS_DECL_NSISTREAMLISTENER153
  NS_DECL_NSIREQUESTOBSERVER153
  NS_DECL_NSIDIRINDEXPARSER153
  // nsIDirIndexParser (52) members; the listener calls keep the context.
  NS_IMETHOD OnStartRequest(nsIRequest* aRequest,
                            nsISupports* aCtxt) override;
  NS_IMETHOD OnStopRequest(nsIRequest* aRequest, nsISupports* aCtxt,
                           nsresult aStatusCode) override;
  NS_IMETHOD OnDataAvailable(nsIRequest* aRequest, nsISupports* aCtxt,
                             nsIInputStream* aStream, uint64_t aSourceOffset,
                             uint32_t aCount) override;
  NS_IMETHOD GetComment(char** aComment) override;
  NS_IMETHOD GetEncoding(char** aEncoding) override;
  NS_IMETHOD SetEncoding(const char* aEncoding) override;

  static already_AddRefed<nsIDirIndexParser153> CreateInstance() {
    RefPtr<nsDirIndexParser> parser = new nsDirIndexParser();
    parser->Init();
    return parser.forget();
  }

  enum fieldType {
    FIELD_UNKNOWN = 0,  // MUST be 0
    FIELD_FILENAME,
    FIELD_DESCRIPTION,
    FIELD_CONTENTLENGTH,
    FIELD_LASTMODIFIED,
    FIELD_CONTENTTYPE,
    FIELD_FILETYPE
  };

 protected:
  nsCOMPtr<nsIDirIndexListener> mListener;

  nsCString mEncoding;
  nsCString mComment;
  nsCString mBuf;
  int32_t mLineStart{0};
  bool mHasDescription{false};
  int mFormat[8]{-1};

  nsresult ProcessData(nsIRequest* aRequest, nsISupports* aCtxt);
  void ParseFormat(const char* aFormatStr);
  void ParseData(nsIDirIndex* aIdx, char* aDataStr, int32_t lineLen);

  struct Field {
    const char* mName;
    fieldType mType;
  };

  static Field gFieldTable[];
};

#endif
