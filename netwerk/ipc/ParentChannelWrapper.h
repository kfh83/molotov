/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef mozilla_net_ParentChannelWrapper_h
#define mozilla_net_ParentChannelWrapper_h

#include "nsIParentChannel.h"
#include "nsIStreamListener.h"

namespace mozilla {
namespace net {

class ParentChannelWrapper : public nsIParentChannel,
                             public nsIParentChannel153 {
 public:
  ParentChannelWrapper(nsIChannel* aChannel, nsIStreamListener153* aListener)
      : mChannel(aChannel), mListener(aListener) {}

  // Registers this nsIParentChannel wrapper with the RedirectChannelRegistrar
  // and holds a reference. aContentParentId identifies the process the redirect
  // is destined for (0 for the parent process).
  void Register(uint64_t aRegistrarId, uint64_t aContentParentId);

  NS_DECL_ISUPPORTS
  NS_DECL_NSIPARENTCHANNEL153
  NS_DECL_NSIPARENTCHANNEL_52_ADAPTER
  NS_FORWARD_NSISTREAMLISTENER153(mListener->)
  NS_FORWARD_NSIREQUESTOBSERVER153(mListener->)
  NS_DECL_NSISTREAMLISTENER_52_ADAPTER

 private:
  virtual ~ParentChannelWrapper() = default;
  const nsCOMPtr<nsIChannel> mChannel;
  const nsCOMPtr<nsIStreamListener153> mListener;
};

}  // namespace net
}  // namespace mozilla

#endif  // mozilla_net_ParentChannelWrapper_h
