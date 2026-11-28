/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "mozilla/dom/DOMEventTarget52.h"

#include "mozilla/BasicEvents.h"
#include "mozilla/ErrorResult.h"
#include "mozilla/EventDispatcher.h"
#include "mozilla/EventListener52Adapter.h"
#include "mozilla/EventListenerManager.h"
#include "mozilla/dom/Event.h"
#include "mozilla/dom/EventTarget.h"
#include "nsCycleCollectionParticipant.h"
#include "nsIDOMEvent.h"
#include "nsIDOMEventListener.h"
#include "nsIGlobalObject.h"
#include "nsIScriptGlobalObject.h"

namespace mozilla::dom {

namespace {

class DOMEventTarget52 final : public nsIDOMEventTarget {
 public:
  explicit DOMEventTarget52(EventTarget* aTarget) : mTarget(aTarget) {}

  NS_DECL_CYCLE_COLLECTING_ISUPPORTS
  NS_DECL_CYCLE_COLLECTION_CLASS(DOMEventTarget52)
  NS_DECL_NSIDOMEVENTTARGET

 private:
  ~DOMEventTarget52() = default;

  nsresult AddListener(const nsAString& aType, nsIDOMEventListener* aListener,
                       const EventListenerFlags& aFlags);
  nsresult RemoveListener(const nsAString& aType,
                          nsIDOMEventListener* aListener,
                          const EventListenerFlags& aFlags);

  RefPtr<EventTarget> mTarget;
};

NS_IMPL_CYCLE_COLLECTION(DOMEventTarget52, mTarget)

NS_IMPL_CYCLE_COLLECTING_ADDREF(DOMEventTarget52)
NS_IMPL_CYCLE_COLLECTING_RELEASE(DOMEventTarget52)

NS_INTERFACE_MAP_BEGIN_CYCLE_COLLECTION(DOMEventTarget52)
  NS_INTERFACE_MAP_ENTRY(nsIDOMEventTarget)
NS_INTERFACE_MAP_END_AGGREGATED(mTarget)

nsresult DOMEventTarget52::AddListener(const nsAString& aType,
                                       nsIDOMEventListener* aListener,
                                       const EventListenerFlags& aFlags) {
  NS_ENSURE_ARG(aListener);
  EventListenerManager* manager = mTarget->GetOrCreateListenerManager();
  NS_ENSURE_STATE(manager);
  RefPtr<EventListener52Adapter> adapter =
      EventListener52Adapter::GetOrCreate(aListener);
  NS_ENSURE_STATE(adapter);
  manager->AddEventListenerByType(adapter, aType, aFlags);
  return NS_OK;
}

nsresult DOMEventTarget52::RemoveListener(const nsAString& aType,
                                          nsIDOMEventListener* aListener,
                                          const EventListenerFlags& aFlags) {
  EventListenerManager* manager = mTarget->GetExistingListenerManager();
  RefPtr<EventListener52Adapter> adapter =
      aListener ? EventListener52Adapter::Get(aListener) : nullptr;
  if (manager && adapter) {
    manager->RemoveEventListenerByType(adapter, aType, aFlags);
  }
  return NS_OK;
}

NS_IMETHODIMP
DOMEventTarget52::AddEventListener(const nsAString& aType,
                                   nsIDOMEventListener* aListener,
                                   bool aUseCapture, bool aWantsUntrusted,
                                   uint8_t aArgc) {
  if (!aWantsUntrusted && aArgc < 2) {
    ErrorResult rv;
    aWantsUntrusted = mTarget->ComputeDefaultWantsUntrusted(rv);
    if (rv.Failed()) {
      return rv.StealNSResult();
    }
  }
  EventListenerFlags flags;
  flags.mCapture = aUseCapture;
  flags.mAllowUntrustedEvents = aWantsUntrusted;
  return AddListener(aType, aListener, flags);
}

NS_IMETHODIMP
DOMEventTarget52::AddSystemEventListener(const nsAString& aType,
                                         nsIDOMEventListener* aListener,
                                         bool aUseCapture,
                                         bool aWantsUntrusted, uint8_t aArgc) {
  if (!aWantsUntrusted && aArgc < 2) {
    ErrorResult rv;
    aWantsUntrusted = mTarget->ComputeDefaultWantsUntrusted(rv);
    if (rv.Failed()) {
      return rv.StealNSResult();
    }
  }
  EventListenerFlags flags;
  flags.mInSystemGroup = true;
  flags.mCapture = aUseCapture;
  flags.mAllowUntrustedEvents = aWantsUntrusted;
  return AddListener(aType, aListener, flags);
}

NS_IMETHODIMP
DOMEventTarget52::RemoveEventListener(const nsAString& aType,
                                      nsIDOMEventListener* aListener,
                                      bool aUseCapture) {
  EventListenerFlags flags;
  flags.mCapture = aUseCapture;
  return RemoveListener(aType, aListener, flags);
}

NS_IMETHODIMP
DOMEventTarget52::RemoveSystemEventListener(const nsAString& aType,
                                            nsIDOMEventListener* aListener,
                                            bool aUseCapture) {
  EventListenerFlags flags;
  flags.mInSystemGroup = true;
  flags.mCapture = aUseCapture;
  return RemoveListener(aType, aListener, flags);
}

MOZ_CAN_RUN_SCRIPT_BOUNDARY NS_IMETHODIMP
DOMEventTarget52::DispatchEvent(nsIDOMEvent* aEvt, bool* aRetVal) {
  RefPtr<Event> event = aEvt ? aEvt->InternalDOMEvent() : nullptr;
  NS_ENSURE_ARG(event);
  RefPtr<EventTarget> target = mTarget;
  ErrorResult rv;
  *aRetVal = target->DispatchEvent(*event, CallerType::System, rv);
  return rv.StealNSResult();
}

EventTarget* DOMEventTarget52::GetTargetForDOMEvent() {
  return mTarget->GetTargetForDOMEvent();
}

EventTarget* DOMEventTarget52::GetTargetForEventTargetChain() {
  return mTarget->GetTargetForEventTargetChain();
}

nsresult DOMEventTarget52::PreHandleEvent(EventChainPreVisitor& aVisitor) {
  mTarget->GetEventTargetParent(aVisitor);
  return NS_OK;
}

nsresult DOMEventTarget52::WillHandleEvent(EventChainPostVisitor& aVisitor) {
  mTarget->WillHandleEvent(aVisitor);
  return NS_OK;
}

MOZ_CAN_RUN_SCRIPT_BOUNDARY nsresult
DOMEventTarget52::PostHandleEvent(EventChainPostVisitor& aVisitor) {
  RefPtr<EventTarget> target = mTarget;
  return target->PostHandleEvent(aVisitor);
}

MOZ_CAN_RUN_SCRIPT_BOUNDARY nsresult DOMEventTarget52::DispatchDOMEvent(
    WidgetEvent* aEvent, nsIDOMEvent* aDOMEvent, nsPresContext* aPresContext,
    nsEventStatus* aEventStatus) {
  RefPtr<Event> event = aDOMEvent ? aDOMEvent->InternalDOMEvent() : nullptr;
  RefPtr<EventTarget> target = mTarget;
  return EventDispatcher::DispatchDOMEvent(target, aEvent, event, aPresContext,
                                           aEventStatus);
}

nsIScriptContext* DOMEventTarget52::GetContextForEventHandlers(nsresult* aRv) {
  *aRv = NS_OK;
  nsCOMPtr<nsIScriptGlobalObject> sgo =
      do_QueryInterface(mTarget->GetRelevantGlobal());
  return sgo ? sgo->GetContext() : nullptr;
}

}  // namespace

already_AddRefed<nsIDOMEventTarget> NewDOMEventTarget52(EventTarget* aTarget) {
  if (!aTarget) {
    return nullptr;
  }
  RefPtr<DOMEventTarget52> tearoff = new DOMEventTarget52(aTarget);
  return tearoff.forget();
}

}  // namespace mozilla::dom
