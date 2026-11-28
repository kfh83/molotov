/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef mozilla_net_WebSocketEventListenerParent_h
#define mozilla_net_WebSocketEventListenerParent_h

#include "mozilla/net/PWebSocketEventListenerParent.h"
#include "nsIWebSocketEventService.h"

namespace mozilla {
namespace net {

class WebSocketEventService;

class WebSocketEventListenerParent final : public PWebSocketEventListenerParent,
                                           public nsIWebSocketEventListener,
                                           public nsIWebSocketEventListener153 {
  friend class PWebSocketEventListenerParent;

 public:
  NS_DECL_ISUPPORTS
  NS_DECL_NSIWEBSOCKETEVENTLISTENER153

  // nsIWebSocketEventListener::webSocketOpened, without the http channel id.
  NS_IMETHOD WebSocketOpened(uint32_t aWebSocketSerialID,
                             const nsAString& aEffectiveURI,
                             const nsACString& aProtocols,
                             const nsACString& aExtensions) override;

  explicit WebSocketEventListenerParent(uint64_t aInnerWindowID);

 private:
  ~WebSocketEventListenerParent();

  mozilla::ipc::IPCResult RecvClose();

  virtual void ActorDestroy(ActorDestroyReason aWhy) override;

  void UnregisterListener();

  RefPtr<WebSocketEventService> mService;
  uint64_t mInnerWindowID;
};

}  // namespace net
}  // namespace mozilla

#endif  // mozilla_net_WebSocketEventListenerParent_h
