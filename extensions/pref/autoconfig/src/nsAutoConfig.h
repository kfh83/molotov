/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef nsAutoConfig_h
#define nsAutoConfig_h

#include "nsIAutoConfig.h"
#include "nsITimer.h"
#include "nsIFile.h"
#include "nsINamed.h"
#include "nsIObserver.h"
#include "nsIStreamListener.h"
#include "nsWeakReference.h"
#include "nsString.h"

class nsIPrefBranch;

class nsAutoConfig final : public nsIAutoConfig,
                           public nsITimerCallback,
                           public nsIStreamListener,
                           public nsIStreamListener153,
                           public nsIObserver,
                           public nsSupportsWeakReference,
                           public nsINamed

{
 public:
  NS_DECL_THREADSAFE_ISUPPORTS
  NS_DECL_NSIAUTOCONFIG
  NS_DECL_NSIREQUESTOBSERVER153
  NS_DECL_NSISTREAMLISTENER153
  NS_DECL_NSISTREAMLISTENER_52_ADAPTER
  NS_DECL_NSIOBSERVER
  NS_DECL_NSITIMERCALLBACK
  NS_DECL_NSINAMED

  nsAutoConfig();
  nsresult Init();

 protected:
  virtual ~nsAutoConfig();
  nsresult downloadAutoConfig();
  nsresult readOfflineFile();
  nsresult evaluateLocalFile(nsIFile* file);
  nsresult writeFailoverFile();
  nsresult getEmailAddr(nsACString& emailAddr);
  nsresult PromptForEMailAddress(nsACString& emailAddress);
  nsCString mBuf;
  nsCOMPtr<nsIPrefBranch> mPrefBranch;
  bool mLoaded;
  nsCOMPtr<nsITimer> mTimer;
  nsCString mConfigURL;
};

#endif
