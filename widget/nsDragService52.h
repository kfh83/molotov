/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef nsDragService52_h_
#define nsDragService52_h_

#include "mozilla/RefPtr.h"
#include "nsIDragService.h"
#include "nsIDragSession.h"

class nsBaseDragService;
class nsBaseDragSession;

// Firefox 52's nsIDragService and nsIDragSession for the drag service and its
// sessions, which implement nsIDragService153 and nsIDragSession153. Each is
// a tear-off: the object's QueryInterface creates it for the 52 IID, it holds
// the object strongly and forwards every other QueryInterface to it. 52's
// drag service also ran the session; these members act on the current
// session.
class nsDragService52 final : public nsIDragService {
 public:
  explicit nsDragService52(nsBaseDragService* aService);

  NS_DECL_ISUPPORTS

  MOZ_CAN_RUN_SCRIPT_BOUNDARY NS_IMETHOD InvokeDragSession(
      nsIDOMNode* aDOMNode, nsIArray* aTransferables,
      nsIScriptableRegion* aRegion, uint32_t aActionType,
      nsContentPolicyType aContentPolicyType) override;
  MOZ_CAN_RUN_SCRIPT_BOUNDARY NS_IMETHOD InvokeDragSessionWithImage(
      nsIDOMNode* aDOMNode, nsIArray* aTransferableArray,
      nsIScriptableRegion* aRegion, uint32_t aActionType, nsIDOMNode* aImage,
      int32_t aImageX, int32_t aImageY, nsIDOMDragEvent* aDragEvent,
      nsIDOMDataTransfer* aDataTransfer) override;
  MOZ_CAN_RUN_SCRIPT_BOUNDARY NS_IMETHOD InvokeDragSessionWithSelection(
      nsISelection* aSelection, nsIArray* aTransferableArray,
      uint32_t aActionType, nsIDOMDragEvent* aDragEvent,
      nsIDOMDataTransfer* aDataTransfer) override;
  NS_IMETHOD GetCurrentSession(nsIDragSession** aSession) override;
  NS_IMETHOD StartDragSession() override;
  MOZ_CAN_RUN_SCRIPT_BOUNDARY NS_IMETHOD EndDragSession(
      bool aDoneDrag) override;
  MOZ_CAN_RUN_SCRIPT_BOUNDARY NS_IMETHOD FireDragEventAtSource(
      mozilla::EventMessage aEventMessage) override;
  MOZ_CAN_RUN_SCRIPT_BOUNDARY NS_IMETHOD Suppress() override;
  NS_IMETHOD Unsuppress() override;
  NS_IMETHOD DragMoved(int32_t aX, int32_t aY) override;
  bool MaybeAddChildProcess(mozilla::dom::ContentParent* aChild) override;

 private:
  ~nsDragService52();

  already_AddRefed<nsBaseDragSession> CurrentSession();

  RefPtr<nsBaseDragService> mService;
};

class nsDragSession52 final : public nsIDragSession {
 public:
  explicit nsDragSession52(nsBaseDragSession* aSession);

  NS_DECL_ISUPPORTS
  NS_DECL_NSIDRAGSESSION

 private:
  ~nsDragSession52();

  RefPtr<nsBaseDragSession> mSession;
};

#endif  // nsDragService52_h_
