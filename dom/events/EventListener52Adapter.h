/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef mozilla_EventListener52Adapter_h_
#define mozilla_EventListener52Adapter_h_

#include "nsCOMPtr.h"
#include "nsCycleCollectionParticipant.h"
#include "nsIDOMEventListener.h"

namespace mozilla {

/**
 * Native nsIDOMEventListener153 that forwards events to a Firefox 52
 * nsIDOMEventListener (usually a JS function wrapped by XPConnect). The event
 * listener manager stores only nsIDOMEventListener153; every 52 entry point
 * taking an nsIDOMEventListener registers the adapter returned by
 * GetOrCreate, and removal looks it up with Get, so adding and removing the
 * same 52 listener reaches the same adapter.
 */
#define NS_EVENTLISTENER52ADAPTER_IID \
  {0x13ea8b3a, 0xa071, 0x49ba, {0x8e, 0x6d, 0x31, 0x84, 0x76, 0x14, 0x3f, 0x8a}}

class EventListener52Adapter final : public nsIDOMEventListener153 {
 public:
  NS_INLINE_DECL_STATIC_IID(NS_EVENTLISTENER52ADAPTER_IID)
  NS_DECL_CYCLE_COLLECTING_ISUPPORTS
  NS_DECL_CYCLE_COLLECTION_CLASS(EventListener52Adapter)
  NS_DECL_NSIDOMEVENTLISTENER153

  // The adapter of aListener (keyed by its XPCOM identity), created on first
  // use. Main thread only.
  static already_AddRefed<EventListener52Adapter> GetOrCreate(
      nsIDOMEventListener* aListener);
  // The existing adapter of aListener, or null.
  static already_AddRefed<EventListener52Adapter> Get(
      nsIDOMEventListener* aListener);

  nsIDOMEventListener* Listener52() const { return mListener; }

 private:
  EventListener52Adapter(nsISupports* aIdentity,
                         nsIDOMEventListener* aListener);
  ~EventListener52Adapter();
  void Forget();

  nsCOMPtr<nsIDOMEventListener> mListener;
  // Key in the adapter map; kept alive by mListener while registered.
  nsISupports* mIdentity;
};

}  // namespace mozilla

#endif  // mozilla_EventListener52Adapter_h_
