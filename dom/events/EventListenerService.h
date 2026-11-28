/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef mozilla_EventListenerService_h_
#define mozilla_EventListenerService_h_

#include "EventListenerManager.h"
#include "jsapi.h"
#include "nsCycleCollectionParticipant.h"
#include "nsIEventListenerService.h"
#include "nsString.h"
#include "nsTHashMap.h"
#include "nsTObserverArray.h"

class nsIMutableArray;

namespace mozilla {
namespace dom {
class EventTarget;
}  // namespace dom

template <typename T>
class Maybe;

class EventListenerChange final : public nsIEventListenerChange,
                                  public nsIEventListenerChange153 {
 public:
  explicit EventListenerChange(dom::EventTarget* aTarget);

  void AddChangedListenerName(nsAtom* aEventName);

  NS_DECL_ISUPPORTS
  NS_DECL_NSIEVENTLISTENERCHANGE
  NS_DECL_NSIEVENTLISTENERCHANGE153

 protected:
  virtual ~EventListenerChange();
  nsCOMPtr<dom::EventTarget> mTarget;
  nsTArray<RefPtr<nsAtom>> mChangedListenerNames;
};

class EventListenerInfo final : public nsIEventListenerInfo,
                                public nsIEventListenerInfo153 {
 public:
  EventListenerInfo(EventListenerManager* aListenerManager,
                    const nsAString& aType,
                    JS::Handle<JSObject*> aScriptedListener,
                    JS::Handle<JSObject*> aScriptedListenerGlobal,
                    bool aCapturing, bool aAllowsUntrusted,
                    bool aInSystemEventGroup, bool aIsHandler);

  NS_DECL_CYCLE_COLLECTING_ISUPPORTS_FINAL
  NS_DECL_CYCLE_COLLECTION_SCRIPT_HOLDER_CLASS_AMBIGUOUS(
      EventListenerInfo, nsIEventListenerInfo153)
  // One set of methods serves both twins; the 153 one adds `enabled`.
  NS_DECL_NSIEVENTLISTENERINFO153

 protected:
  virtual ~EventListenerInfo();

  bool GetJSVal(JSContext* aCx, Maybe<JSAutoRealm>& aAr,
                JS::MutableHandle<JS::Value> aJSVal);

  RefPtr<EventListenerManager> mListenerManager;
  nsString mType;
  JS::Heap<JSObject*> mScriptedListener;  // May be null.
  // mScriptedListener may be a cross-compartment wrapper so we cannot use it
  // with JSAutoRealm because CCWs are not associated with a single realm. We
  // use this global instead (must be same-compartment with mScriptedListener
  // and must be non-null if mScriptedListener is non-null).
  JS::Heap<JSObject*> mScriptedListenerGlobal;
  bool mCapturing;
  bool mAllowsUntrusted;
  bool mInSystemEventGroup;
  bool mIsHandler;
};

class EventListenerService final : public nsIEventListenerService,
                                   public nsIEventListenerService153 {
  ~EventListenerService();

 public:
  EventListenerService();
  NS_DECL_ISUPPORTS
  NS_DECL_NSIEVENTLISTENERSERVICE153

  // nsIEventListenerService (Firefox 52); addListenerChangeListener and
  // removeListenerChangeListener are shared with the 153 declaration.
  NS_IMETHOD GetListenerInfoFor(nsIDOMEventTarget* aEventTarget,
                                uint32_t* aCount,
                                nsIEventListenerInfo*** aOutArray) override;
  NS_IMETHOD GetEventTargetChainFor(nsIDOMEventTarget* aEventTarget,
                                    bool aComposed, uint32_t* aCount,
                                    nsIDOMEventTarget*** aOutArray) override;
  NS_IMETHOD HasListenersFor(nsIDOMEventTarget* aEventTarget,
                             const nsAString& aType, bool* aRetVal) override;
  NS_IMETHOD AddSystemEventListener(nsIDOMEventTarget* aTarget,
                                    const nsAString& aType,
                                    nsIDOMEventListener* aListener,
                                    bool aUseCapture) override;
  NS_IMETHOD RemoveSystemEventListener(nsIDOMEventTarget* aTarget,
                                       const nsAString& aType,
                                       nsIDOMEventListener* aListener,
                                       bool aUseCapture) override;
  NS_IMETHOD AddListenerForAllEvents(nsIDOMEventTarget* aTarget,
                                     nsIDOMEventListener* aListener,
                                     bool aUseCapture, bool aWantsUntrusted,
                                     bool aSystemEventGroup) override;
  NS_IMETHOD RemoveListenerForAllEvents(nsIDOMEventTarget* aTarget,
                                        nsIDOMEventListener* aListener,
                                        bool aUseCapture,
                                        bool aSystemEventGroup) override;

  static void NotifyAboutMainThreadListenerChange(dom::EventTarget* aTarget,
                                                  nsAtom* aName) {
    if (sInstance) {
      sInstance->NotifyAboutMainThreadListenerChangeInternal(aTarget, aName);
    }
  }

  void NotifyPendingChanges();

 private:
  void NotifyAboutMainThreadListenerChangeInternal(dom::EventTarget* aTarget,
                                                   nsAtom* aName);
  nsTObserverArray<nsCOMPtr<nsIListenerChangeListener>> mChangeListeners;
  nsCOMPtr<nsIMutableArray> mPendingListenerChanges;
  nsTHashMap<nsISupportsHashKey, RefPtr<EventListenerChange>>
      mPendingListenerChangesSet;

  static EventListenerService* sInstance;
};

}  // namespace mozilla

#endif  // mozilla_EventListenerService_h_
