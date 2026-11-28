/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "nsDragService52.h"

#include "mozilla/PresShell.h"
#include "mozilla/dom/DataTransfer.h"
#include "mozilla/dom/Document.h"
#include "mozilla/dom/DragEvent.h"
#include "mozilla/dom/Event.h"
#include "mozilla/dom/Selection.h"
#include "nsBaseDragService.h"
#include "nsIDOMDataTransfer.h"
#include "nsIDOMDocument.h"
#include "nsIDOMDragEvent.h"
#include "nsIDOMNode.h"
#include "nsISelection.h"
#include "nsITransferable.h"
#include "nsPrimitiveHelpers.h"
#include "nsQueryObject.h"
#include "nsXULAppAPI.h"

using namespace mozilla;
using namespace mozilla::dom;

static already_AddRefed<DragEvent> DragEventFrom52(nsIDOMDragEvent* aEvent) {
  RefPtr<Event> event = do_QueryObject(aEvent);
  RefPtr<DragEvent> dragEvent = event ? event->AsDragEvent() : nullptr;
  return dragEvent.forget();
}

static already_AddRefed<DataTransfer> DataTransferFrom52(
    nsIDOMDataTransfer* aDataTransfer) {
  RefPtr<DataTransfer> dataTransfer = do_QueryObject(aDataTransfer);
  return dataTransfer.forget();
}

template <class T>
static nsresult Out52(nsISupports* aObject, T** aResult) {
  nsCOMPtr<T> result = do_QueryInterface(aObject);
  result.forget(aResult);
  return NS_OK;
}

//-------------------------------------------------------------------------
// nsDragService52

nsDragService52::nsDragService52(nsBaseDragService* aService)
    : mService(aService) {}

nsDragService52::~nsDragService52() = default;

NS_IMPL_ADDREF(nsDragService52)
NS_IMPL_RELEASE(nsDragService52)

NS_IMETHODIMP
nsDragService52::QueryInterface(REFNSIID aIID, void** aResult) {
  if (aIID.Equals(NS_GET_IID(nsIDragService))) {
    NS_ADDREF_THIS();
    *aResult = static_cast<nsIDragService*>(this);
    return NS_OK;
  }
  return mService->QueryInterface(aIID, aResult);
}

already_AddRefed<nsBaseDragSession> nsDragService52::CurrentSession() {
  nsCOMPtr<nsIDragSession153> session;
  mService->GetCurrentSession(nullptr, getter_AddRefs(session));
  RefPtr<nsBaseDragSession> base = static_cast<nsBaseDragSession*>(
      static_cast<nsIDragSession153*>(session.get()));
  return base.forget();
}

NS_IMETHODIMP
nsDragService52::InvokeDragSession(nsIDOMNode* aDOMNode,
                                   nsIArray* aTransferables,
                                   nsIScriptableRegion* aRegion,
                                   uint32_t aActionType,
                                   nsContentPolicyType aContentPolicyType) {
  nsCOMPtr<nsINode> node = do_QueryInterface(aDOMNode);
  NS_ENSURE_TRUE(node, NS_ERROR_INVALID_ARG);
  NS_ENSURE_TRUE(mService->mSuppressLevel == 0, NS_ERROR_FAILURE);

  RefPtr<Document> doc = node->OwnerDoc();
  PresShell* presShell = doc->GetPresShell();
  NS_ENSURE_TRUE(presShell, NS_ERROR_FAILURE);
  nsCOMPtr<nsIWidget> widget = presShell->GetRootWidget();
  NS_ENSURE_TRUE(widget, NS_ERROR_FAILURE);

  RefPtr<nsBaseDragSession> session =
      mService->CreateDragSession().downcast<nsBaseDragSession>();
  if (XRE_IsParentProcess()) {
    mService->mCurrentParentDragSession = session;
  }
  nsCOMPtr<nsIPrincipal> principal = node->NodePrincipal();
  nsCOMPtr<nsIPolicyContainer> policyContainer = doc->GetPolicyContainer();
  nsCOMPtr<nsICookieJarSettings> cookieJarSettings = doc->CookieJarSettings();
  return session->InvokeDragSession(widget, node, principal, policyContainer,
                                    cookieJarSettings, aTransferables,
                                    aActionType, aContentPolicyType);
}

NS_IMETHODIMP
nsDragService52::InvokeDragSessionWithImage(
    nsIDOMNode* aDOMNode, nsIArray* aTransferableArray,
    nsIScriptableRegion* aRegion, uint32_t aActionType, nsIDOMNode* aImage,
    int32_t aImageX, int32_t aImageY, nsIDOMDragEvent* aDragEvent,
    nsIDOMDataTransfer* aDataTransfer) {
  nsCOMPtr<nsINode> node = do_QueryInterface(aDOMNode);
  NS_ENSURE_TRUE(node, NS_ERROR_INVALID_ARG);
  nsCOMPtr<nsINode> image = do_QueryInterface(aImage);
  RefPtr<DragEvent> dragEvent = DragEventFrom52(aDragEvent);
  NS_ENSURE_TRUE(dragEvent, NS_ERROR_NULL_POINTER);
  RefPtr<DataTransfer> dataTransfer = DataTransferFrom52(aDataTransfer);

  RefPtr<Document> doc = node->OwnerDoc();
  nsCOMPtr<nsIPrincipal> principal = node->NodePrincipal();
  nsCOMPtr<nsIPolicyContainer> policyContainer = doc->GetPolicyContainer();
  nsCOMPtr<nsICookieJarSettings> cookieJarSettings = doc->CookieJarSettings();
  RefPtr<nsBaseDragService> service = mService;
  return service->InvokeDragSessionWithImage(
      node, principal, policyContainer, cookieJarSettings, aTransferableArray,
      aActionType, image, aImageX, aImageY, dragEvent, dataTransfer);
}

NS_IMETHODIMP
nsDragService52::InvokeDragSessionWithSelection(
    nsISelection* aSelection, nsIArray* aTransferableArray,
    uint32_t aActionType, nsIDOMDragEvent* aDragEvent,
    nsIDOMDataTransfer* aDataTransfer) {
  NS_ENSURE_TRUE(aSelection, NS_ERROR_NULL_POINTER);
  // Selection answers nsISelection with its nsISupports pointer.
  RefPtr<Selection> selection =
      static_cast<Selection*>(static_cast<nsISupports*>(aSelection));
  RefPtr<DragEvent> dragEvent = DragEventFrom52(aDragEvent);
  NS_ENSURE_TRUE(dragEvent, NS_ERROR_NULL_POINTER);
  RefPtr<DataTransfer> dataTransfer = DataTransferFrom52(aDataTransfer);

  nsCOMPtr<nsINode> target = nsINode::FromEventTargetOrNull(
      dragEvent->GetOriginalTarget());
  if (!target) {
    target = selection->GetFocusNode();
  }
  NS_ENSURE_TRUE(target, NS_ERROR_NULL_POINTER);
  RefPtr<Document> doc = target->OwnerDoc();
  nsCOMPtr<nsIPrincipal> principal = target->NodePrincipal();
  nsCOMPtr<nsIPolicyContainer> policyContainer = doc->GetPolicyContainer();
  nsCOMPtr<nsICookieJarSettings> cookieJarSettings = doc->CookieJarSettings();
  RefPtr<nsBaseDragService> service = mService;
  return service->InvokeDragSessionWithSelection(
      selection, principal, policyContainer, cookieJarSettings,
      aTransferableArray, aActionType, dragEvent, dataTransfer, target);
}

NS_IMETHODIMP
nsDragService52::GetCurrentSession(nsIDragSession** aSession) {
  RefPtr<nsBaseDragSession> session = CurrentSession();
  return Out52(static_cast<nsIDragSession153*>(session.get()), aSession);
}

NS_IMETHODIMP
nsDragService52::StartDragSession() {
  nsCOMPtr<nsIWidget> widget =
      nsBaseDragService::GetWidgetFromWidgetProvider(nullptr);
  NS_ENSURE_TRUE(widget, NS_ERROR_FAILURE);
  NS_ENSURE_TRUE(mService->StartDragSession(widget), NS_ERROR_FAILURE);
  return NS_OK;
}

NS_IMETHODIMP
nsDragService52::EndDragSession(bool aDoneDrag) {
  RefPtr<nsBaseDragSession> session = CurrentSession();
  NS_ENSURE_TRUE(session, NS_ERROR_FAILURE);
  return session->EndDragSession(aDoneDrag, 0);
}

NS_IMETHODIMP
nsDragService52::FireDragEventAtSource(EventMessage aEventMessage) {
  RefPtr<nsBaseDragSession> session = CurrentSession();
  NS_ENSURE_TRUE(session, NS_ERROR_FAILURE);
  return session->FireDragEventAtSource(aEventMessage, 0);
}

NS_IMETHODIMP
nsDragService52::Suppress() {
  RefPtr<nsBaseDragService> service = mService;
  return service->Suppress();
}

NS_IMETHODIMP
nsDragService52::Unsuppress() { return mService->Unsuppress(); }

NS_IMETHODIMP
nsDragService52::DragMoved(int32_t aX, int32_t aY) {
  RefPtr<nsBaseDragSession> session = CurrentSession();
  NS_ENSURE_TRUE(session, NS_ERROR_FAILURE);
  return session->DragMoved(aX, aY);
}

bool nsDragService52::MaybeAddChildProcess(ContentParent* aChild) {
  // 153 tracks the browsers taking part in a drag, not content processes.
  return false;
}

//-------------------------------------------------------------------------
// nsDragSession52

nsDragSession52::nsDragSession52(nsBaseDragSession* aSession)
    : mSession(aSession) {}

nsDragSession52::~nsDragSession52() = default;

NS_IMPL_ADDREF(nsDragSession52)
NS_IMPL_RELEASE(nsDragSession52)

NS_IMETHODIMP
nsDragSession52::QueryInterface(REFNSIID aIID, void** aResult) {
  if (aIID.Equals(NS_GET_IID(nsIDragSession))) {
    NS_ADDREF_THIS();
    *aResult = static_cast<nsIDragSession*>(this);
    return NS_OK;
  }
  return mSession->QueryInterface(aIID, aResult);
}

NS_IMETHODIMP
nsDragSession52::GetCanDrop(bool* aCanDrop) {
  return mSession->GetCanDrop(aCanDrop);
}

NS_IMETHODIMP
nsDragSession52::SetCanDrop(bool aCanDrop) {
  return mSession->SetCanDrop(aCanDrop);
}

NS_IMETHODIMP
nsDragSession52::GetOnlyChromeDrop(bool* aOnlyChromeDrop) {
  return mSession->GetOnlyChromeDrop(aOnlyChromeDrop);
}

NS_IMETHODIMP
nsDragSession52::SetOnlyChromeDrop(bool aOnlyChromeDrop) {
  return mSession->SetOnlyChromeDrop(aOnlyChromeDrop);
}

NS_IMETHODIMP
nsDragSession52::GetDragAction(uint32_t* aDragAction) {
  return mSession->GetDragAction(aDragAction);
}

NS_IMETHODIMP
nsDragSession52::SetDragAction(uint32_t aDragAction) {
  return mSession->SetDragAction(aDragAction);
}

NS_IMETHODIMP
nsDragSession52::GetTargetSize(nsSize* aTargetSize) {
  *aTargetSize = mSession->mTargetSize;
  return NS_OK;
}

NS_IMETHODIMP
nsDragSession52::SetTargetSize(nsSize aTargetSize) {
  mSession->mTargetSize = aTargetSize;
  return NS_OK;
}

NS_IMETHODIMP
nsDragSession52::GetNumDropItems(uint32_t* aNumDropItems) {
  return mSession->GetNumDropItems(aNumDropItems);
}

NS_IMETHODIMP
nsDragSession52::GetSourceDocument(nsIDOMDocument** aSourceDocument) {
  return Out52(ToSupports(mSession->mSourceDocument), aSourceDocument);
}

NS_IMETHODIMP
nsDragSession52::GetSourceNode(nsIDOMNode** aSourceNode) {
  nsCOMPtr<nsINode> node;
  nsresult rv = mSession->GetSourceNode(getter_AddRefs(node));
  NS_ENSURE_SUCCESS(rv, rv);
  return Out52(node, aSourceNode);
}

NS_IMETHODIMP
nsDragSession52::GetDataTransfer(nsIDOMDataTransfer** aDataTransfer) {
  return Out52(ToSupports(mSession->GetDataTransfer()), aDataTransfer);
}

NS_IMETHODIMP
nsDragSession52::SetDataTransfer(nsIDOMDataTransfer* aDataTransfer) {
  RefPtr<DataTransfer> dataTransfer = DataTransferFrom52(aDataTransfer);
  mSession->SetDataTransfer(dataTransfer);
  return NS_OK;
}

NS_IMETHODIMP
nsDragSession52::GetData(nsITransferable* aTransferable, uint32_t aItemIndex) {
  nsCOMPtr<nsITransferable153> transferable = do_QueryInterface(aTransferable);
  NS_ENSURE_ARG(transferable);
  return mSession->GetData(transferable, aItemIndex);
}

NS_IMETHODIMP
nsDragSession52::IsDataFlavorSupported(const char* aDataFlavor,
                                       bool* _retval) {
  return mSession->IsDataFlavorSupported(
      nsPrimitiveHelpers::FlavorFrom52(aDataFlavor), _retval);
}

NS_IMETHODIMP
nsDragSession52::UserCancelled() { return mSession->UserCancelled(); }

NS_IMETHODIMP
nsDragSession52::DragEventDispatchedToChildProcess() {
  return mSession->DragEventDispatchedToChildProcess();
}

NS_IMETHODIMP
nsDragSession52::UpdateDragEffect() { return mSession->UpdateDragEffect(); }
