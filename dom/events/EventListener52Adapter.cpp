/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "mozilla/EventListener52Adapter.h"

#include "mozilla/dom/Event.h"
#include "nsIDOMEvent.h"
#include "nsTHashMap.h"
#include "nsThreadUtils.h"

namespace mozilla {

using AdapterMap =
    nsTHashMap<nsPtrHashKey<nsISupports>, EventListener52Adapter*>;

// Allocated while any adapter is alive.
static AdapterMap* sAdapters = nullptr;

NS_IMPL_CYCLE_COLLECTION_CLASS(EventListener52Adapter)

NS_IMPL_CYCLE_COLLECTION_UNLINK_BEGIN(EventListener52Adapter)
  tmp->Forget();
  NS_IMPL_CYCLE_COLLECTION_UNLINK(mListener)
NS_IMPL_CYCLE_COLLECTION_UNLINK_END

NS_IMPL_CYCLE_COLLECTION_TRAVERSE_BEGIN(EventListener52Adapter)
  NS_IMPL_CYCLE_COLLECTION_TRAVERSE(mListener)
NS_IMPL_CYCLE_COLLECTION_TRAVERSE_END

NS_IMPL_CYCLE_COLLECTING_ADDREF(EventListener52Adapter)
NS_IMPL_CYCLE_COLLECTING_RELEASE(EventListener52Adapter)

NS_INTERFACE_MAP_BEGIN_CYCLE_COLLECTION(EventListener52Adapter)
  NS_INTERFACE_MAP_ENTRY(nsIDOMEventListener153)
  NS_INTERFACE_MAP_ENTRY_CONCRETE(EventListener52Adapter)
  NS_INTERFACE_MAP_ENTRY(nsISupports)
NS_INTERFACE_MAP_END

EventListener52Adapter::EventListener52Adapter(nsISupports* aIdentity,
                                               nsIDOMEventListener* aListener)
    : mListener(aListener), mIdentity(aIdentity) {}

EventListener52Adapter::~EventListener52Adapter() { Forget(); }

void EventListener52Adapter::Forget() {
  if (!mIdentity) {
    return;
  }
  MOZ_ASSERT(sAdapters);
  sAdapters->Remove(mIdentity);
  mIdentity = nullptr;
  if (sAdapters->IsEmpty()) {
    delete sAdapters;
    sAdapters = nullptr;
  }
}

/* static */
already_AddRefed<EventListener52Adapter> EventListener52Adapter::Get(
    nsIDOMEventListener* aListener) {
  MOZ_ASSERT(NS_IsMainThread());
  if (!aListener || !sAdapters) {
    return nullptr;
  }
  nsCOMPtr<nsISupports> identity = do_QueryInterface(aListener);
  RefPtr<EventListener52Adapter> adapter = sAdapters->Get(identity);
  return adapter.forget();
}

/* static */
already_AddRefed<EventListener52Adapter> EventListener52Adapter::GetOrCreate(
    nsIDOMEventListener* aListener) {
  MOZ_ASSERT(NS_IsMainThread());
  if (!aListener) {
    return nullptr;
  }
  nsCOMPtr<nsISupports> identity = do_QueryInterface(aListener);
  if (!sAdapters) {
    sAdapters = new AdapterMap();
  }
  RefPtr<EventListener52Adapter> adapter =
      sAdapters->LookupOrInsertWith(identity, [&] {
        return new EventListener52Adapter(identity, aListener);
      });
  return adapter.forget();
}

NS_IMETHODIMP
EventListener52Adapter::HandleEvent(dom::Event* aEvent) {
  nsCOMPtr<nsIDOMEventListener> listener = mListener;
  if (!listener) {
    return NS_OK;
  }
  nsCOMPtr<nsIDOMEvent> event = do_QueryInterface(aEvent);
  return listener->HandleEvent(event);
}

}  // namespace mozilla
