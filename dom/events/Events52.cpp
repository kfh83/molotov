/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "Events52.h"

#include <cmath>

#include "chrome/common/ipc_message_utils.h"
#include "mozilla/BasicEvents.h"
#include "mozilla/ContentEvents.h"
#include "mozilla/MiscEvents.h"
#include "mozilla/MouseEvents.h"
#include "mozilla/TextEvents.h"
#include "mozilla/dom/BindingUtils.h"
#include "mozilla/dom/AnimationEvent.h"
#include "mozilla/dom/BeforeUnloadEvent.h"
#include "mozilla/dom/BrowsingContext.h"
#include "mozilla/dom/ClipboardEvent.h"
#include "mozilla/dom/CommandEvent.h"
#include "mozilla/dom/CustomEvent.h"
#include "mozilla/dom/DOMRect.h"
#include "mozilla/dom/DataTransfer.h"
#include "mozilla/dom/DragEvent.h"
#include "mozilla/dom/Element.h"
#include "mozilla/dom/Event.h"
#include "mozilla/dom/EventTarget.h"
#include "mozilla/dom/FileList.h"
#include "mozilla/dom/FocusEvent.h"
#include "mozilla/dom/KeyboardEvent.h"
#include "mozilla/dom/MouseEvent.h"
#include "mozilla/dom/NotifyPaintEvent.h"
#include "mozilla/dom/PaintRequest.h"
#include "mozilla/dom/ScriptSettings.h"
#include "mozilla/dom/SimpleGestureEvent.h"
#include "mozilla/dom/TimeEvent.h"
#include "mozilla/dom/TransitionEvent.h"
#include "mozilla/dom/UIEvent.h"
#include "nsAtom.h"
#include "nsContentUtils.h"
#include "nsCycleCollectionParticipant.h"
#include "nsGlobalWindowInner.h"
#include "nsIDOMAnimationEvent.h"
#include "nsIDOMBeforeUnloadEvent.h"
#include "nsIDOMClientRect.h"
#include "nsIDOMClientRectList.h"
#include "nsIDOMClipboardEvent.h"
#include "nsIDOMCommandEvent.h"
#include "nsIDOMCustomEvent.h"
#include "nsIDOMDataTransfer.h"
#include "nsIDOMDragEvent.h"
#include "nsIDOMElement.h"
#include "nsIDOMEventTarget.h"
#include "nsIDOMFileList.h"
#include "nsIDOMFocusEvent.h"
#include "nsIDOMKeyEvent.h"
#include "nsIDOMNode.h"
#include "nsIDOMNotifyPaintEvent.h"
#include "nsIDOMPaintRequest.h"
#include "nsIDOMSimpleGestureEvent.h"
#include "nsIDOMTimeEvent.h"
#include "nsIDOMTransitionEvent.h"
#include "nsIVariant.h"
#include "nsIXPConnect.h"
#include "nsPIDOMWindow.h"
#include "xpcpublic.h"

namespace mozilla::dom {

template <class T>
static nsresult Out52(nsISupports* aObject, T** aResult) {
  nsCOMPtr<T> result = do_QueryInterface(aObject);
  result.forget(aResult);
  return NS_OK;
}

static nsGlobalWindowInner* InnerWindow52(mozIDOMWindow* aView) {
  return aView ? nsGlobalWindowInner::Cast(aView) : nullptr;
}

static int32_t Floor52(double aValue) {
  return static_cast<int32_t>(std::floor(aValue));
}

class Event52 final : public nsIDOMTimeEvent,
                      public nsIDOMDragEvent,
                      public nsIDOMKeyEvent,
                      public nsIDOMFocusEvent,
                      public nsIDOMSimpleGestureEvent,
                      public nsIDOMAnimationEvent,
                      public nsIDOMTransitionEvent,
                      public nsIDOMBeforeUnloadEvent,
                      public nsIDOMClipboardEvent,
                      public nsIDOMCommandEvent,
                      public nsIDOMCustomEvent,
                      public nsIDOMNotifyPaintEvent {
 public:
  explicit Event52(Event* aEvent) : mEvent(aEvent) {}

  static bool Answers(Event* aEvent, REFNSIID aIID);

  NS_DECL_CYCLE_COLLECTING_ISUPPORTS
  NS_DECL_CYCLE_COLLECTION_CLASS_AMBIGUOUS(Event52, nsIDOMTimeEvent)

  // nsIDOMEvent
  NS_IMETHOD GetType(nsAString& aType) override;
  NS_IMETHOD GetTarget(nsIDOMEventTarget** aTarget) override;
  NS_IMETHOD GetCurrentTarget(nsIDOMEventTarget** aCurrentTarget) override;
  NS_IMETHOD GetEventPhase(uint16_t* aEventPhase) override;
  NS_IMETHOD GetBubbles(bool* aBubbles) override;
  NS_IMETHOD GetCancelable(bool* aCancelable) override;
  NS_IMETHOD GetTimeStamp(DOMTimeStamp* aTimeStamp) override;
  NS_IMETHOD StopPropagation(void) override;
  NS_IMETHOD PreventDefault(void) override;
  virtual void InitEvent(const nsAString& eventTypeArg, bool canBubbleArg,
                         bool cancelableArg) override;
  NS_IMETHOD GetDefaultPrevented(bool* aDefaultPrevented) override;
  NS_IMETHOD StopImmediatePropagation(void) override;
  NS_IMETHOD GetOriginalTarget(nsIDOMEventTarget** aOriginalTarget) override;
  NS_IMETHOD GetExplicitOriginalTarget(
      nsIDOMEventTarget** aExplicitOriginalTarget) override;
  NS_IMETHOD GetPreventDefault(bool* _retval) override;
  NS_IMETHOD GetIsTrusted(bool* aIsTrusted) override;
  NS_IMETHOD GetCancelBubble(bool* aCancelBubble) override;
  NS_IMETHOD SetCancelBubble(bool aCancelBubble) override;
  NS_IMETHOD DuplicatePrivateData(void) override;
  NS_IMETHOD SetTarget(nsIDOMEventTarget* aTarget) override;
  NS_IMETHOD_(bool) IsDispatchStopped(void) override;
  NS_IMETHOD_(WidgetEvent*) WidgetEventPtr(void) override;
  NS_IMETHOD_(void) SetTrusted(bool aTrusted) override;
  NS_IMETHOD_(void) Serialize(IPC::Message* aMsg,
                              bool aSerializeInterfaceType) override;
  NS_IMETHOD_(bool) Deserialize(const IPC::Message* aMsg,
                                PickleIterator* aIter) override;
  NS_IMETHOD_(void) SetOwner(EventTarget* aOwner) override;
  NS_IMETHOD_(Event*) InternalDOMEvent(void) override;
  NS_IMETHOD StopCrossProcessForwarding(void) override;

  // nsIDOMUIEvent; GetDetail(int32_t*) serves nsIDOMTimeEvent too.
  NS_IMETHOD GetView(mozIDOMWindowProxy** aView) override;
  NS_IMETHOD GetDetail(int32_t* aDetail) override;
  NS_IMETHOD InitUIEvent(const nsAString& typeArg, bool canBubbleArg,
                         bool cancelableArg, mozIDOMWindow* viewArg,
                         int32_t detailArg) override;
  NS_IMETHOD GetLayerX(int32_t* aLayerX) override;
  NS_IMETHOD GetLayerY(int32_t* aLayerY) override;
  NS_IMETHOD GetPageX(int32_t* aPageX) override;
  NS_IMETHOD GetPageY(int32_t* aPageY) override;
  NS_IMETHOD GetWhich(uint32_t* aWhich) override;
  MOZ_CAN_RUN_SCRIPT_BOUNDARY NS_IMETHOD
  GetRangeParent(nsIDOMNode** aRangeParent) override;
  MOZ_CAN_RUN_SCRIPT_BOUNDARY NS_IMETHOD
  GetRangeOffset(int32_t* aRangeOffset) override;
  NS_IMETHOD GetIsChar(bool* aIsChar) override;
  virtual Event* AsEvent(void) override;

  // nsIDOMMouseEvent; the modifier getters and getModifierState serve
  // nsIDOMKeyEvent too, getRelatedTarget nsIDOMFocusEvent.
  NS_IMETHOD GetScreenX(int32_t* aScreenX) override;
  NS_IMETHOD GetScreenY(int32_t* aScreenY) override;
  NS_IMETHOD GetMozMovementX(int32_t* aMozMovementX) override;
  NS_IMETHOD GetMozMovementY(int32_t* aMozMovementY) override;
  NS_IMETHOD GetClientX(int32_t* aClientX) override;
  NS_IMETHOD GetClientY(int32_t* aClientY) override;
  NS_IMETHOD GetCtrlKey(bool* aCtrlKey) override;
  NS_IMETHOD GetShiftKey(bool* aShiftKey) override;
  NS_IMETHOD GetAltKey(bool* aAltKey) override;
  NS_IMETHOD GetMetaKey(bool* aMetaKey) override;
  NS_IMETHOD GetButton(int16_t* aButton) override;
  NS_IMETHOD GetButtons(uint16_t* aButtons) override;
  NS_IMETHOD GetRelatedTarget(nsIDOMEventTarget** aRelatedTarget) override;
  NS_IMETHOD InitMouseEvent(const nsAString& typeArg, bool canBubbleArg,
                            bool cancelableArg, mozIDOMWindow* viewArg,
                            int32_t detailArg, int32_t screenXArg,
                            int32_t screenYArg, int32_t clientXArg,
                            int32_t clientYArg, bool ctrlKeyArg,
                            bool altKeyArg, bool shiftKeyArg, bool metaKeyArg,
                            uint16_t buttonArg,
                            nsIDOMEventTarget* relatedTargetArg) override;
  NS_IMETHOD GetMozPressure(float* aMozPressure) override;
  NS_IMETHOD GetMozInputSource(uint16_t* aMozInputSource) override;
  NS_IMETHOD GetModifierState(const nsAString& keyArg, bool* _retval) override;

  // nsIDOMDragEvent
  NS_IMETHOD GetDataTransfer(nsIDOMDataTransfer** aDataTransfer) override;

  // nsIDOMKeyEvent
  NS_IMETHOD GetCharCode(uint32_t* aCharCode) override;
  NS_IMETHOD GetKeyCode(uint32_t* aKeyCode) override;
  NS_IMETHOD InitKeyEvent(const nsAString& typeArg, bool canBubbleArg,
                          bool cancelableArg, mozIDOMWindow* viewArg,
                          bool ctrlKeyArg, bool altKeyArg, bool shiftKeyArg,
                          bool metaKeyArg, uint32_t keyCodeArg,
                          uint32_t charCodeArg) override;
  NS_IMETHOD GetLocation(uint32_t* aLocation) override;
  NS_IMETHOD GetRepeat(bool* aRepeat) override;
  NS_IMETHOD GetKey(nsAString& aKey) override;

  // nsIDOMSimpleGestureEvent
  NS_IMETHOD GetAllowedDirections(uint32_t* aAllowedDirections) override;
  NS_IMETHOD SetAllowedDirections(uint32_t aAllowedDirections) override;
  NS_IMETHOD GetDirection(uint32_t* aDirection) override;
  NS_IMETHOD GetDelta(double* aDelta) override;
  NS_IMETHOD GetClickCount(uint32_t* aClickCount) override;

  // nsIDOMAnimationEvent and nsIDOMTransitionEvent
  NS_IMETHOD GetAnimationName(nsAString& aAnimationName) override;
  NS_IMETHOD GetPropertyName(nsAString& aPropertyName) override;
  NS_IMETHOD GetElapsedTime(float* aElapsedTime) override;
  NS_IMETHOD GetPseudoElement(nsAString& aPseudoElement) override;

  // nsIDOMBeforeUnloadEvent
  NS_IMETHOD GetReturnValue(nsAString& aReturnValue) override;
  NS_IMETHOD SetReturnValue(const nsAString& aReturnValue) override;

  // nsIDOMClipboardEvent
  NS_IMETHOD GetClipboardData(nsIDOMDataTransfer** aClipboardData) override;
  NS_IMETHOD InitClipboardEvent(const nsAString& typeArg, bool canBubbleArg,
                                bool cancelableArg,
                                nsIDOMDataTransfer* clipboardData) override;

  // nsIDOMCommandEvent
  NS_IMETHOD GetCommand(nsAString& aCommand) override;
  NS_IMETHOD InitCommandEvent(const nsAString& typeArg, bool canBubbleArg,
                              bool canCancelArg,
                              const nsAString& command) override;

  // nsIDOMCustomEvent
  NS_IMETHOD GetDetail(nsIVariant** aDetail) override;
  NS_IMETHOD InitCustomEvent(const nsAString& typeArg, bool canBubbleArg,
                             bool cancelableArg,
                             nsIVariant* detailArg) override;

  // nsIDOMNotifyPaintEvent
  NS_IMETHOD GetClientRects(nsIDOMClientRectList** aClientRects) override;
  NS_IMETHOD GetBoundingClientRect(
      nsIDOMClientRect** aBoundingClientRect) override;
  NS_IMETHOD GetPaintRequests(nsISupports** aPaintRequests) override;
  NS_IMETHOD GetTransactionId(uint64_t* aTransactionId) override;

 private:
  ~Event52() = default;

  WidgetEvent* Widget() const { return mEvent->WidgetEventPtr(); }
  UIEvent* UI() const { return mEvent->AsUIEvent(); }
  MouseEvent* Mouse() const { return mEvent->AsMouseEvent(); }
  KeyboardEvent* Key() const { return mEvent->AsKeyboardEvent(); }
  template <class T>
  T* OfClass(EventClassID aClass) const {
    return Widget()->mClass == aClass ? static_cast<T*>(mEvent.get())
                                      : nullptr;
  }

  RefPtr<Event> mEvent;
};

NS_IMPL_CYCLE_COLLECTION(Event52, mEvent)

NS_IMPL_CYCLE_COLLECTING_ADDREF(Event52)
NS_IMPL_CYCLE_COLLECTING_RELEASE(Event52)

bool Event52::Answers(Event* aEvent, REFNSIID aIID) {
  WidgetEvent* widget = aEvent->WidgetEventPtr();
  if (aIID.Equals(NS_GET_IID(nsIDOMEvent))) {
    return true;
  }
  if (aIID.Equals(NS_GET_IID(nsIDOMUIEvent))) {
    return aEvent->AsUIEvent();
  }
  if (aIID.Equals(NS_GET_IID(nsIDOMMouseEvent))) {
    return aEvent->AsMouseEvent();
  }
  if (aIID.Equals(NS_GET_IID(nsIDOMDragEvent))) {
    return aEvent->AsDragEvent();
  }
  if (aIID.Equals(NS_GET_IID(nsIDOMKeyEvent))) {
    return aEvent->AsKeyboardEvent();
  }
  if (aIID.Equals(NS_GET_IID(nsIDOMFocusEvent))) {
    return widget->mClass == eFocusEventClass && aEvent->AsUIEvent();
  }
  if (aIID.Equals(NS_GET_IID(nsIDOMSimpleGestureEvent))) {
    return widget->mClass == eSimpleGestureEventClass && aEvent->AsMouseEvent();
  }
  if (aIID.Equals(NS_GET_IID(nsIDOMTimeEvent))) {
    return aEvent->AsTimeEvent();
  }
  if (aIID.Equals(NS_GET_IID(nsIDOMAnimationEvent))) {
    return widget->mClass == eAnimationEventClass;
  }
  if (aIID.Equals(NS_GET_IID(nsIDOMTransitionEvent))) {
    return widget->mClass == eTransitionEventClass;
  }
  if (aIID.Equals(NS_GET_IID(nsIDOMBeforeUnloadEvent))) {
    return aEvent->AsBeforeUnloadEvent();
  }
  if (aIID.Equals(NS_GET_IID(nsIDOMClipboardEvent))) {
    return widget->mClass == eClipboardEventClass;
  }
  if (aIID.Equals(NS_GET_IID(nsIDOMCommandEvent))) {
    return widget->mClass == eCommandEventClass;
  }
  if (aIID.Equals(NS_GET_IID(nsIDOMCustomEvent))) {
    return aEvent->AsCustomEvent();
  }
  if (aIID.Equals(NS_GET_IID(nsIDOMNotifyPaintEvent))) {
    return aEvent->AsNotifyPaintEvent();
  }
  return false;
}

NS_IMETHODIMP
Event52::QueryInterface(REFNSIID aIID, void** aInstancePtr) {
  if (TopThreeWordsEquals(aIID, NS_GET_IID(nsXPCOMCycleCollectionParticipant),
                          NS_GET_IID(nsCycleCollectionISupports))) {
    if (LowWordEquals(aIID, NS_GET_IID(nsXPCOMCycleCollectionParticipant))) {
      *aInstancePtr = NS_CYCLE_COLLECTION_PARTICIPANT(Event52);
      return NS_OK;
    }
    if (LowWordEquals(aIID, NS_GET_IID(nsCycleCollectionISupports))) {
      *aInstancePtr = NS_CYCLE_COLLECTION_CLASSNAME(Event52)::Upcast(this);
      return NS_OK;
    }
  }
  if (!Answers(mEvent, aIID)) {
    return mEvent->QueryInterface(aIID, aInstancePtr);
  }
  nsISupports* found;
  if (aIID.Equals(NS_GET_IID(nsIDOMEvent))) {
    found = static_cast<nsIDOMEvent*>(this);
  } else if (aIID.Equals(NS_GET_IID(nsIDOMUIEvent))) {
    found = static_cast<nsIDOMUIEvent*>(static_cast<nsIDOMKeyEvent*>(this));
  } else if (aIID.Equals(NS_GET_IID(nsIDOMMouseEvent))) {
    found =
        static_cast<nsIDOMMouseEvent*>(static_cast<nsIDOMDragEvent*>(this));
  } else if (aIID.Equals(NS_GET_IID(nsIDOMDragEvent))) {
    found = static_cast<nsIDOMDragEvent*>(this);
  } else if (aIID.Equals(NS_GET_IID(nsIDOMKeyEvent))) {
    found = static_cast<nsIDOMKeyEvent*>(this);
  } else if (aIID.Equals(NS_GET_IID(nsIDOMFocusEvent))) {
    found = static_cast<nsIDOMFocusEvent*>(this);
  } else if (aIID.Equals(NS_GET_IID(nsIDOMSimpleGestureEvent))) {
    found = static_cast<nsIDOMSimpleGestureEvent*>(this);
  } else if (aIID.Equals(NS_GET_IID(nsIDOMTimeEvent))) {
    found = static_cast<nsIDOMTimeEvent*>(this);
  } else if (aIID.Equals(NS_GET_IID(nsIDOMAnimationEvent))) {
    found = static_cast<nsIDOMAnimationEvent*>(this);
  } else if (aIID.Equals(NS_GET_IID(nsIDOMTransitionEvent))) {
    found = static_cast<nsIDOMTransitionEvent*>(this);
  } else if (aIID.Equals(NS_GET_IID(nsIDOMBeforeUnloadEvent))) {
    found = static_cast<nsIDOMBeforeUnloadEvent*>(this);
  } else if (aIID.Equals(NS_GET_IID(nsIDOMClipboardEvent))) {
    found = static_cast<nsIDOMClipboardEvent*>(this);
  } else if (aIID.Equals(NS_GET_IID(nsIDOMCommandEvent))) {
    found = static_cast<nsIDOMCommandEvent*>(this);
  } else if (aIID.Equals(NS_GET_IID(nsIDOMCustomEvent))) {
    found = static_cast<nsIDOMCustomEvent*>(this);
  } else {
    found = static_cast<nsIDOMNotifyPaintEvent*>(this);
  }
  NS_ADDREF(found);
  *aInstancePtr = found;
  return NS_OK;
}

// nsIDOMEvent

NS_IMETHODIMP
Event52::GetType(nsAString& aType) {
  mEvent->GetType(aType);
  return NS_OK;
}

NS_IMETHODIMP
Event52::GetTarget(nsIDOMEventTarget** aTarget) {
  return Out52(mEvent->GetTarget(), aTarget);
}

NS_IMETHODIMP
Event52::GetCurrentTarget(nsIDOMEventTarget** aCurrentTarget) {
  return Out52(mEvent->GetCurrentTarget(), aCurrentTarget);
}

NS_IMETHODIMP
Event52::GetEventPhase(uint16_t* aEventPhase) {
  *aEventPhase = mEvent->EventPhase();
  return NS_OK;
}

NS_IMETHODIMP
Event52::GetBubbles(bool* aBubbles) {
  *aBubbles = mEvent->Bubbles();
  return NS_OK;
}

NS_IMETHODIMP
Event52::GetCancelable(bool* aCancelable) {
  *aCancelable = mEvent->Cancelable();
  return NS_OK;
}

NS_IMETHODIMP
Event52::GetTimeStamp(DOMTimeStamp* aTimeStamp) {
  *aTimeStamp = static_cast<DOMTimeStamp>(mEvent->TimeStamp());
  return NS_OK;
}

NS_IMETHODIMP
Event52::StopPropagation() {
  mEvent->StopPropagation();
  return NS_OK;
}

NS_IMETHODIMP
Event52::PreventDefault() {
  mEvent->PreventDefault();
  return NS_OK;
}

void Event52::InitEvent(const nsAString& aType, bool aCanBubble,
                        bool aCancelable) {
  mEvent->InitEvent(aType, aCanBubble, aCancelable);
}

NS_IMETHODIMP
Event52::GetDefaultPrevented(bool* aDefaultPrevented) {
  *aDefaultPrevented = mEvent->DefaultPrevented();
  return NS_OK;
}

NS_IMETHODIMP
Event52::StopImmediatePropagation() {
  mEvent->StopImmediatePropagation();
  return NS_OK;
}

NS_IMETHODIMP
Event52::GetOriginalTarget(nsIDOMEventTarget** aOriginalTarget) {
  return Out52(mEvent->GetOriginalTarget(), aOriginalTarget);
}

NS_IMETHODIMP
Event52::GetExplicitOriginalTarget(nsIDOMEventTarget** aTarget) {
  return Out52(mEvent->GetExplicitOriginalTarget(), aTarget);
}

NS_IMETHODIMP
Event52::GetPreventDefault(bool* aRetVal) {
  *aRetVal = mEvent->DefaultPrevented();
  return NS_OK;
}

NS_IMETHODIMP
Event52::GetIsTrusted(bool* aIsTrusted) {
  *aIsTrusted = mEvent->IsTrusted();
  return NS_OK;
}

NS_IMETHODIMP
Event52::GetCancelBubble(bool* aCancelBubble) {
  *aCancelBubble = mEvent->CancelBubble();
  return NS_OK;
}

NS_IMETHODIMP
Event52::SetCancelBubble(bool aCancelBubble) {
  mEvent->SetCancelBubble(aCancelBubble);
  return NS_OK;
}

NS_IMETHODIMP
Event52::DuplicatePrivateData() {
  mEvent->DuplicatePrivateData();
  return NS_OK;
}

NS_IMETHODIMP
Event52::SetTarget(nsIDOMEventTarget* aTarget) {
  nsCOMPtr<EventTarget> target = do_QueryInterface(aTarget);
  mEvent->SetTarget(target);
  return NS_OK;
}

NS_IMETHODIMP_(bool)
Event52::IsDispatchStopped() { return mEvent->IsDispatchStopped(); }

NS_IMETHODIMP_(WidgetEvent*)
Event52::WidgetEventPtr() { return mEvent->WidgetEventPtr(); }

NS_IMETHODIMP_(void)
Event52::SetTrusted(bool aTrusted) { mEvent->SetTrusted(aTrusted); }

NS_IMETHODIMP_(void)
Event52::Serialize(IPC::Message* aMsg, bool aSerializeInterfaceType) {
  IPC::MessageWriter writer(*aMsg);
  mEvent->Serialize(&writer, aSerializeInterfaceType);
}

NS_IMETHODIMP_(bool)
Event52::Deserialize(const IPC::Message* aMsg, PickleIterator* aIter) {
  // 153 readers start at the beginning of the message; a 52 caller's
  // iterator position can't be honored.
  return false;
}

NS_IMETHODIMP_(void)
Event52::SetOwner(EventTarget* aOwner) { mEvent->SetOwner(aOwner); }

NS_IMETHODIMP_(Event*)
Event52::InternalDOMEvent() { return mEvent; }

NS_IMETHODIMP
Event52::StopCrossProcessForwarding() {
  mEvent->StopCrossProcessForwarding();
  return NS_OK;
}

// nsIDOMUIEvent

NS_IMETHODIMP
Event52::GetView(mozIDOMWindowProxy** aView) {
  *aView = nullptr;
  UIEvent* ui = UI();
  NS_ENSURE_STATE(ui);
  Nullable<WindowProxyHolder> view = ui->GetView();
  if (!view.IsNull()) {
    nsCOMPtr<mozIDOMWindowProxy> window = view.Value().get()->GetDOMWindow();
    window.forget(aView);
  }
  return NS_OK;
}

NS_IMETHODIMP
Event52::GetDetail(int32_t* aDetail) {
  if (TimeEvent* time = mEvent->AsTimeEvent()) {
    *aDetail = time->Detail();
    return NS_OK;
  }
  UIEvent* ui = UI();
  NS_ENSURE_STATE(ui);
  *aDetail = ui->Detail();
  return NS_OK;
}

NS_IMETHODIMP
Event52::InitUIEvent(const nsAString& aType, bool aCanBubble,
                     bool aCancelable, mozIDOMWindow* aView,
                     int32_t aDetail) {
  UIEvent* ui = UI();
  NS_ENSURE_STATE(ui);
  ui->InitUIEvent(aType, aCanBubble, aCancelable, InnerWindow52(aView),
                  aDetail);
  return NS_OK;
}

NS_IMETHODIMP
Event52::GetLayerX(int32_t* aLayerX) {
  UIEvent* ui = UI();
  NS_ENSURE_STATE(ui);
  *aLayerX = ui->LayerX();
  return NS_OK;
}

NS_IMETHODIMP
Event52::GetLayerY(int32_t* aLayerY) {
  UIEvent* ui = UI();
  NS_ENSURE_STATE(ui);
  *aLayerY = ui->LayerY();
  return NS_OK;
}

NS_IMETHODIMP
Event52::GetPageX(int32_t* aPageX) {
  if (MouseEvent* mouse = Mouse()) {
    *aPageX = Floor52(mouse->PageX());
    return NS_OK;
  }
  WidgetEvent* widget = Widget();
  *aPageX = Floor52(
      Event::GetPageCoords(mEvent->mPresContext, widget,
                           LayoutDeviceDoublePoint(widget->mRefPoint.x,
                                                   widget->mRefPoint.y),
                           CSSDoublePoint())
          .x);
  return NS_OK;
}

NS_IMETHODIMP
Event52::GetPageY(int32_t* aPageY) {
  if (MouseEvent* mouse = Mouse()) {
    *aPageY = Floor52(mouse->PageY());
    return NS_OK;
  }
  WidgetEvent* widget = Widget();
  *aPageY = Floor52(
      Event::GetPageCoords(mEvent->mPresContext, widget,
                           LayoutDeviceDoublePoint(widget->mRefPoint.x,
                                                   widget->mRefPoint.y),
                           CSSDoublePoint())
          .y);
  return NS_OK;
}

NS_IMETHODIMP
Event52::GetWhich(uint32_t* aWhich) {
  UIEvent* ui = UI();
  NS_ENSURE_STATE(ui);
  *aWhich = ui->Which(CallerType::System);
  return NS_OK;
}

NS_IMETHODIMP
Event52::GetRangeParent(nsIDOMNode** aRangeParent) {
  *aRangeParent = nullptr;
  RefPtr<UIEvent> ui = UI();
  NS_ENSURE_STATE(ui);
  nsCOMPtr<nsINode> node = ui->GetRangeParent();
  return Out52(node, aRangeParent);
}

NS_IMETHODIMP
Event52::GetRangeOffset(int32_t* aRangeOffset) {
  RefPtr<UIEvent> ui = UI();
  NS_ENSURE_STATE(ui);
  *aRangeOffset = ui->RangeOffset();
  return NS_OK;
}

NS_IMETHODIMP
Event52::GetIsChar(bool* aIsChar) {
  // 52's mIsChar marked the keypress events that input a character.
  WidgetKeyboardEvent* key = Widget()->AsKeyboardEvent();
  *aIsChar = key && key->mMessage == eKeyPress && key->mCharCode != 0;
  return NS_OK;
}

Event* Event52::AsEvent() { return mEvent; }

// nsIDOMMouseEvent

#define MOUSE52_GETTER(_name, _type, _expr) \
  NS_IMETHODIMP                             \
  Event52::_name(_type* aResult) {          \
    MouseEvent* mouse = Mouse();            \
    NS_ENSURE_STATE(mouse);                 \
    *aResult = _expr;                       \
    return NS_OK;                           \
  }

MOUSE52_GETTER(GetScreenX, int32_t,
               Floor52(mouse->ScreenX(CallerType::System)))
MOUSE52_GETTER(GetScreenY, int32_t,
               Floor52(mouse->ScreenY(CallerType::System)))
MOUSE52_GETTER(GetMozMovementX, int32_t, mouse->MovementX())
MOUSE52_GETTER(GetMozMovementY, int32_t, mouse->MovementY())
MOUSE52_GETTER(GetClientX, int32_t, Floor52(mouse->ClientX()))
MOUSE52_GETTER(GetClientY, int32_t, Floor52(mouse->ClientY()))
MOUSE52_GETTER(GetButton, int16_t, mouse->Button())
MOUSE52_GETTER(GetButtons, uint16_t, mouse->Buttons())
MOUSE52_GETTER(GetMozPressure, float, mouse->MozPressure(CallerType::System))
MOUSE52_GETTER(GetMozInputSource, uint16_t,
               mouse->InputSource(CallerType::System))

#undef MOUSE52_GETTER

#define MODIFIER52_GETTER(_name, _method)                \
  NS_IMETHODIMP                                          \
  Event52::_name(bool* aResult) {                        \
    if (KeyboardEvent* key = Key()) {                    \
      *aResult = key->_method();                         \
    } else if (MouseEvent* mouse = Mouse()) {            \
      *aResult = mouse->_method();                       \
    } else {                                             \
      return NS_ERROR_UNEXPECTED;                        \
    }                                                    \
    return NS_OK;                                        \
  }

MODIFIER52_GETTER(GetCtrlKey, CtrlKey)
MODIFIER52_GETTER(GetShiftKey, ShiftKey)
MODIFIER52_GETTER(GetAltKey, AltKey)
MODIFIER52_GETTER(GetMetaKey, MetaKey)

#undef MODIFIER52_GETTER

NS_IMETHODIMP
Event52::GetModifierState(const nsAString& aKey, bool* aRetVal) {
  if (KeyboardEvent* key = Key()) {
    *aRetVal = key->GetModifierState(aKey, CallerType::System);
  } else if (MouseEvent* mouse = Mouse()) {
    *aRetVal = mouse->GetModifierState(aKey);
  } else {
    return NS_ERROR_UNEXPECTED;
  }
  return NS_OK;
}

NS_IMETHODIMP
Event52::GetRelatedTarget(nsIDOMEventTarget** aRelatedTarget) {
  nsCOMPtr<EventTarget> target;
  if (MouseEvent* mouse = Mouse()) {
    target = mouse->GetRelatedTarget();
  } else if (FocusEvent* focus = OfClass<FocusEvent>(eFocusEventClass)) {
    target = focus->GetRelatedTarget();
  } else {
    return NS_ERROR_UNEXPECTED;
  }
  return Out52(target, aRelatedTarget);
}

NS_IMETHODIMP
Event52::InitMouseEvent(const nsAString& aType, bool aCanBubble,
                        bool aCancelable, mozIDOMWindow* aView,
                        int32_t aDetail, int32_t aScreenX, int32_t aScreenY,
                        int32_t aClientX, int32_t aClientY, bool aCtrlKey,
                        bool aAltKey, bool aShiftKey, bool aMetaKey,
                        uint16_t aButton, nsIDOMEventTarget* aRelatedTarget) {
  MouseEvent* mouse = Mouse();
  NS_ENSURE_STATE(mouse);
  nsCOMPtr<EventTarget> related = do_QueryInterface(aRelatedTarget);
  mouse->InitMouseEvent(aType, aCanBubble, aCancelable, InnerWindow52(aView),
                        aDetail, aScreenX, aScreenY, aClientX, aClientY,
                        aCtrlKey, aAltKey, aShiftKey, aMetaKey, aButton,
                        related);
  return NS_OK;
}

// nsIDOMDragEvent

NS_IMETHODIMP
Event52::GetDataTransfer(nsIDOMDataTransfer** aDataTransfer) {
  DragEvent* drag = mEvent->AsDragEvent();
  NS_ENSURE_STATE(drag);
  RefPtr<DataTransfer> dataTransfer = drag->GetDataTransfer();
  return Out52(ToSupports(dataTransfer), aDataTransfer);
}

// nsIDOMKeyEvent

NS_IMETHODIMP
Event52::GetCharCode(uint32_t* aCharCode) {
  KeyboardEvent* key = Key();
  NS_ENSURE_STATE(key);
  *aCharCode = key->CharCode();
  return NS_OK;
}

NS_IMETHODIMP
Event52::GetKeyCode(uint32_t* aKeyCode) {
  KeyboardEvent* key = Key();
  NS_ENSURE_STATE(key);
  *aKeyCode = key->KeyCode();
  return NS_OK;
}

NS_IMETHODIMP
Event52::InitKeyEvent(const nsAString& aType, bool aCanBubble,
                      bool aCancelable, mozIDOMWindow* aView, bool aCtrlKey,
                      bool aAltKey, bool aShiftKey, bool aMetaKey,
                      uint32_t aKeyCode, uint32_t aCharCode) {
  KeyboardEvent* key = Key();
  NS_ENSURE_STATE(key);
  WidgetKeyboardEvent* keyEvent = Widget()->AsKeyboardEvent();
  NS_ENSURE_TRUE(!keyEvent->mFlags.mIsBeingDispatched, NS_OK);
  key->InitUIEvent(aType, aCanBubble, aCancelable, InnerWindow52(aView), 0);
  keyEvent->InitBasicModifiers(aCtrlKey, aAltKey, aShiftKey, aMetaKey);
  keyEvent->mKeyCode = aKeyCode;
  keyEvent->mCharCode = aCharCode;
  return NS_OK;
}

NS_IMETHODIMP
Event52::GetLocation(uint32_t* aLocation) {
  KeyboardEvent* key = Key();
  NS_ENSURE_STATE(key);
  *aLocation = key->Location();
  return NS_OK;
}

NS_IMETHODIMP
Event52::GetRepeat(bool* aRepeat) {
  KeyboardEvent* key = Key();
  NS_ENSURE_STATE(key);
  *aRepeat = key->Repeat();
  return NS_OK;
}

NS_IMETHODIMP
Event52::GetKey(nsAString& aKey) {
  KeyboardEvent* key = Key();
  NS_ENSURE_STATE(key);
  key->GetKey(aKey);
  return NS_OK;
}

// nsIDOMSimpleGestureEvent

#define GESTURE52_GETTER(_name, _type, _method)                            \
  NS_IMETHODIMP                                                            \
  Event52::_name(_type* aResult) {                                         \
    SimpleGestureEvent* gesture =                                          \
        OfClass<SimpleGestureEvent>(eSimpleGestureEventClass);             \
    NS_ENSURE_STATE(gesture);                                              \
    *aResult = gesture->_method();                                         \
    return NS_OK;                                                          \
  }

GESTURE52_GETTER(GetAllowedDirections, uint32_t, AllowedDirections)
GESTURE52_GETTER(GetDirection, uint32_t, Direction)
GESTURE52_GETTER(GetDelta, double, Delta)
GESTURE52_GETTER(GetClickCount, uint32_t, ClickCount)

#undef GESTURE52_GETTER

NS_IMETHODIMP
Event52::SetAllowedDirections(uint32_t aAllowedDirections) {
  SimpleGestureEvent* gesture =
      OfClass<SimpleGestureEvent>(eSimpleGestureEventClass);
  NS_ENSURE_STATE(gesture);
  gesture->SetAllowedDirections(aAllowedDirections);
  return NS_OK;
}

// nsIDOMAnimationEvent and nsIDOMTransitionEvent

NS_IMETHODIMP
Event52::GetAnimationName(nsAString& aAnimationName) {
  AnimationEvent* animation = OfClass<AnimationEvent>(eAnimationEventClass);
  NS_ENSURE_STATE(animation);
  animation->GetAnimationName(aAnimationName);
  return NS_OK;
}

NS_IMETHODIMP
Event52::GetPropertyName(nsAString& aPropertyName) {
  TransitionEvent* transition =
      OfClass<TransitionEvent>(eTransitionEventClass);
  NS_ENSURE_STATE(transition);
  transition->GetPropertyName(aPropertyName);
  return NS_OK;
}

NS_IMETHODIMP
Event52::GetElapsedTime(float* aElapsedTime) {
  if (AnimationEvent* animation =
          OfClass<AnimationEvent>(eAnimationEventClass)) {
    *aElapsedTime = animation->ElapsedTime();
  } else if (TransitionEvent* transition =
                 OfClass<TransitionEvent>(eTransitionEventClass)) {
    *aElapsedTime = transition->ElapsedTime();
  } else {
    return NS_ERROR_UNEXPECTED;
  }
  return NS_OK;
}

NS_IMETHODIMP
Event52::GetPseudoElement(nsAString& aPseudoElement) {
  if (AnimationEvent* animation =
          OfClass<AnimationEvent>(eAnimationEventClass)) {
    animation->GetPseudoElement(aPseudoElement);
  } else if (TransitionEvent* transition =
                 OfClass<TransitionEvent>(eTransitionEventClass)) {
    transition->GetPseudoElement(aPseudoElement);
  } else {
    return NS_ERROR_UNEXPECTED;
  }
  return NS_OK;
}

// nsIDOMBeforeUnloadEvent

NS_IMETHODIMP
Event52::GetReturnValue(nsAString& aReturnValue) {
  BeforeUnloadEvent* beforeUnload = mEvent->AsBeforeUnloadEvent();
  NS_ENSURE_STATE(beforeUnload);
  beforeUnload->GetReturnValue(aReturnValue);
  return NS_OK;
}

NS_IMETHODIMP
Event52::SetReturnValue(const nsAString& aReturnValue) {
  BeforeUnloadEvent* beforeUnload = mEvent->AsBeforeUnloadEvent();
  NS_ENSURE_STATE(beforeUnload);
  beforeUnload->SetReturnValue(aReturnValue);
  return NS_OK;
}

// nsIDOMClipboardEvent

NS_IMETHODIMP
Event52::GetClipboardData(nsIDOMDataTransfer** aClipboardData) {
  ClipboardEvent* clipboard = OfClass<ClipboardEvent>(eClipboardEventClass);
  NS_ENSURE_STATE(clipboard);
  RefPtr<DataTransfer> dataTransfer = clipboard->GetClipboardData();
  return Out52(ToSupports(dataTransfer), aClipboardData);
}

NS_IMETHODIMP
Event52::InitClipboardEvent(const nsAString& aType, bool aCanBubble,
                            bool aCancelable,
                            nsIDOMDataTransfer* aClipboardData) {
  ClipboardEvent* clipboard = OfClass<ClipboardEvent>(eClipboardEventClass);
  NS_ENSURE_STATE(clipboard);
  RefPtr<DataTransfer> dataTransfer = do_QueryObject(aClipboardData);
  clipboard->InitClipboardEvent(aType, aCanBubble, aCancelable, dataTransfer);
  return NS_OK;
}

// nsIDOMCommandEvent

NS_IMETHODIMP
Event52::GetCommand(nsAString& aCommand) {
  CommandEvent* command = OfClass<CommandEvent>(eCommandEventClass);
  NS_ENSURE_STATE(command);
  command->GetCommand(aCommand);
  return NS_OK;
}

NS_IMETHODIMP
Event52::InitCommandEvent(const nsAString& aType, bool aCanBubble,
                          bool aCancelable, const nsAString& aCommand) {
  WidgetCommandEvent* command = Widget()->AsCommandEvent();
  NS_ENSURE_STATE(command);
  NS_ENSURE_TRUE(!command->mFlags.mIsBeingDispatched, NS_OK);
  mEvent->InitEvent(aType, aCanBubble, aCancelable);
  command->mCommand = NS_Atomize(aCommand);
  return NS_OK;
}

// nsIDOMCustomEvent

NS_IMETHODIMP
Event52::GetDetail(nsIVariant** aDetail) {
  *aDetail = nullptr;
  CustomEvent* custom = mEvent->AsCustomEvent();
  NS_ENSURE_STATE(custom);
  AutoJSAPI jsapi;
  if (!jsapi.Init(custom->GetParentObject()) &&
      !jsapi.Init(xpc::PrivilegedJunkScope())) {
    return NS_ERROR_FAILURE;
  }
  JSContext* cx = jsapi.cx();
  JS::Rooted<JS::Value> detail(cx);
  custom->GetDetail(cx, &detail);
  if (detail.isNull()) {
    return NS_OK;
  }
  return nsContentUtils::XPConnect()->JSToVariant(cx, detail, aDetail);
}

NS_IMETHODIMP
Event52::InitCustomEvent(const nsAString& aType, bool aCanBubble,
                         bool aCancelable, nsIVariant* aDetail) {
  CustomEvent* custom = mEvent->AsCustomEvent();
  NS_ENSURE_STATE(custom);
  NS_ENSURE_TRUE(!Widget()->mFlags.mIsBeingDispatched, NS_OK);
  AutoJSAPI jsapi;
  if (!jsapi.Init(custom->GetParentObject()) &&
      !jsapi.Init(xpc::PrivilegedJunkScope())) {
    return NS_ERROR_FAILURE;
  }
  JSContext* cx = jsapi.cx();
  JS::Rooted<JS::Value> detail(cx, JS::NullValue());
  if (aDetail && NS_WARN_IF(!VariantToJsval(cx, aDetail, &detail))) {
    JS_ClearPendingException(cx);
    return NS_ERROR_FAILURE;
  }
  custom->InitCustomEvent(cx, aType, aCanBubble, aCancelable, detail);
  return NS_OK;
}

// nsIDOMNotifyPaintEvent

NS_IMETHODIMP
Event52::GetClientRects(nsIDOMClientRectList** aClientRects) {
  NotifyPaintEvent* paint = mEvent->AsNotifyPaintEvent();
  NS_ENSURE_STATE(paint);
  RefPtr<DOMRectList> rects = paint->ClientRects(SystemCallerGuarantee());
  return Out52(rects, aClientRects);
}

NS_IMETHODIMP
Event52::GetBoundingClientRect(nsIDOMClientRect** aBoundingClientRect) {
  NotifyPaintEvent* paint = mEvent->AsNotifyPaintEvent();
  NS_ENSURE_STATE(paint);
  RefPtr<DOMRect> rect = paint->BoundingClientRect(SystemCallerGuarantee());
  return Out52(ToSupports(rect), aBoundingClientRect);
}

NS_IMETHODIMP
Event52::GetPaintRequests(nsISupports** aPaintRequests) {
  NotifyPaintEvent* paint = mEvent->AsNotifyPaintEvent();
  NS_ENSURE_STATE(paint);
  RefPtr<PaintRequestList> requests =
      paint->PaintRequests(SystemCallerGuarantee());
  return Out52(ToSupports(requests), aPaintRequests);
}

NS_IMETHODIMP
Event52::GetTransactionId(uint64_t* aTransactionId) {
  NotifyPaintEvent* paint = mEvent->AsNotifyPaintEvent();
  NS_ENSURE_STATE(paint);
  *aTransactionId = paint->TransactionId(SystemCallerGuarantee());
  return NS_OK;
}

nsresult QueryEvent52(Event* aEvent, REFNSIID aIID, void** aResult) {
  if (!Event52::Answers(aEvent, aIID)) {
    return NS_NOINTERFACE;
  }
  RefPtr<Event52> tearoff = new Event52(aEvent);
  return tearoff->QueryInterface(aIID, aResult);
}

// DataTransfer

class DataTransfer52 final : public nsIDOMDataTransfer {
 public:
  explicit DataTransfer52(DataTransfer* aDataTransfer)
      : mDataTransfer(aDataTransfer) {}

  NS_DECL_CYCLE_COLLECTING_ISUPPORTS
  NS_DECL_CYCLE_COLLECTION_CLASS(DataTransfer52)
  NS_DECL_NSIDOMDATATRANSFER

 private:
  ~DataTransfer52() = default;

  RefPtr<DataTransfer> mDataTransfer;
};

NS_IMPL_CYCLE_COLLECTION(DataTransfer52, mDataTransfer)

NS_IMPL_CYCLE_COLLECTING_ADDREF(DataTransfer52)
NS_IMPL_CYCLE_COLLECTING_RELEASE(DataTransfer52)

NS_INTERFACE_MAP_BEGIN_CYCLE_COLLECTION(DataTransfer52)
  NS_INTERFACE_MAP_ENTRY(nsIDOMDataTransfer)
NS_INTERFACE_MAP_END_AGGREGATED(mDataTransfer)

NS_IMETHODIMP
DataTransfer52::GetDropEffect(nsAString& aDropEffect) {
  mDataTransfer->GetDropEffect(aDropEffect);
  return NS_OK;
}

NS_IMETHODIMP
DataTransfer52::SetDropEffect(const nsAString& aDropEffect) {
  mDataTransfer->SetDropEffect(aDropEffect);
  return NS_OK;
}

NS_IMETHODIMP
DataTransfer52::GetEffectAllowed(nsAString& aEffectAllowed) {
  mDataTransfer->GetEffectAllowed(aEffectAllowed);
  return NS_OK;
}

NS_IMETHODIMP
DataTransfer52::SetEffectAllowed(const nsAString& aEffectAllowed) {
  mDataTransfer->SetEffectAllowed(aEffectAllowed);
  return NS_OK;
}

NS_IMETHODIMP
DataTransfer52::GetFiles(nsIDOMFileList** aFiles) {
  // The XPCOM interface is for system code, as in 52.
  RefPtr<FileList> files =
      mDataTransfer->GetFiles(*nsContentUtils::GetSystemPrincipal());
  return Out52(ToSupports(files), aFiles);
}

NS_IMETHODIMP
DataTransfer52::SetDragImage(nsIDOMElement* aImage, int32_t aX, int32_t aY) {
  nsCOMPtr<Element> image = do_QueryInterface(aImage);
  if (image) {
    mDataTransfer->SetDragImage(*image, aX, aY);
  }
  return NS_OK;
}

NS_IMETHODIMP
DataTransfer52::AddElement(nsIDOMElement* aElement) {
  NS_ENSURE_TRUE(aElement, NS_ERROR_NULL_POINTER);
  nsCOMPtr<Element> element = do_QueryInterface(aElement);
  NS_ENSURE_TRUE(element, NS_ERROR_INVALID_ARG);
  ErrorResult rv;
  mDataTransfer->AddElement(*element, rv);
  return rv.StealNSResult();
}

NS_IMETHODIMP
DataTransfer52::GetMozItemCount(uint32_t* aMozItemCount) {
  *aMozItemCount = mDataTransfer->MozItemCount();
  return NS_OK;
}

NS_IMETHODIMP
DataTransfer52::GetMozCursor(nsAString& aMozCursor) {
  mDataTransfer->GetMozCursor(aMozCursor);
  return NS_OK;
}

NS_IMETHODIMP
DataTransfer52::SetMozCursor(const nsAString& aMozCursor) {
  mDataTransfer->SetMozCursor(aMozCursor);
  return NS_OK;
}

NS_IMETHODIMP
DataTransfer52::MozTypesAt(uint32_t aIndex, nsISupports** aTypes) {
  ErrorResult rv;
  RefPtr<DOMStringList> types = mDataTransfer->MozTypesAt(aIndex, rv);
  if (rv.Failed()) {
    *aTypes = nullptr;
    return rv.StealNSResult();
  }
  *aTypes = ToSupports(types.forget().take());
  return NS_OK;
}

NS_IMETHODIMP
DataTransfer52::GetMozUserCancelled(bool* aMozUserCancelled) {
  *aMozUserCancelled = mDataTransfer->MozUserCancelled();
  return NS_OK;
}

NS_IMETHODIMP
DataTransfer52::GetMozSourceNode(nsIDOMNode** aMozSourceNode) {
  nsCOMPtr<nsINode> node = mDataTransfer->GetMozSourceNode();
  return Out52(node, aMozSourceNode);
}

NS_IMETHODIMP
DataTransfer52::GetDropEffectInt(uint32_t* aDropEffectInt) {
  *aDropEffectInt = mDataTransfer->DropEffectInt();
  return NS_OK;
}

NS_IMETHODIMP
DataTransfer52::SetDropEffectInt(uint32_t aDropEffectInt) {
  mDataTransfer->SetDropEffectInt(aDropEffectInt);
  return NS_OK;
}

NS_IMETHODIMP
DataTransfer52::GetEffectAllowedInt(uint32_t* aEffectAllowedInt) {
  *aEffectAllowedInt = mDataTransfer->EffectAllowedInt();
  return NS_OK;
}

NS_IMETHODIMP
DataTransfer52::SetEffectAllowedInt(uint32_t aEffectAllowedInt) {
  mDataTransfer->mEffectAllowed = aEffectAllowedInt;
  return NS_OK;
}

nsresult QueryDataTransfer52(DataTransfer* aDataTransfer, REFNSIID aIID,
                             void** aResult) {
  if (!aIID.Equals(NS_GET_IID(nsIDOMDataTransfer))) {
    return NS_NOINTERFACE;
  }
  RefPtr<DataTransfer52> tearoff = new DataTransfer52(aDataTransfer);
  tearoff.forget(reinterpret_cast<nsIDOMDataTransfer**>(aResult));
  return NS_OK;
}

// PaintRequest

class PaintRequest52 final : public nsIDOMPaintRequest {
 public:
  explicit PaintRequest52(PaintRequest* aRequest) : mRequest(aRequest) {}

  NS_DECL_CYCLE_COLLECTING_ISUPPORTS
  NS_DECL_CYCLE_COLLECTION_CLASS(PaintRequest52)
  NS_DECL_NSIDOMPAINTREQUEST

 private:
  ~PaintRequest52() = default;

  RefPtr<PaintRequest> mRequest;
};

NS_IMPL_CYCLE_COLLECTION(PaintRequest52, mRequest)

NS_IMPL_CYCLE_COLLECTING_ADDREF(PaintRequest52)
NS_IMPL_CYCLE_COLLECTING_RELEASE(PaintRequest52)

NS_INTERFACE_MAP_BEGIN_CYCLE_COLLECTION(PaintRequest52)
  NS_INTERFACE_MAP_ENTRY(nsIDOMPaintRequest)
NS_INTERFACE_MAP_END_AGGREGATED(mRequest)

NS_IMETHODIMP
PaintRequest52::GetClientRect(nsIDOMClientRect** aClientRect) {
  RefPtr<DOMRect> rect = mRequest->ClientRect();
  return Out52(ToSupports(rect), aClientRect);
}

NS_IMETHODIMP
PaintRequest52::GetXPCOMReason(nsAString& aReason) {
  mRequest->GetReason(aReason);
  return NS_OK;
}

nsresult QueryPaintRequest52(PaintRequest* aRequest, REFNSIID aIID,
                             void** aResult) {
  if (!aIID.Equals(NS_GET_IID(nsIDOMPaintRequest))) {
    return NS_NOINTERFACE;
  }
  RefPtr<PaintRequest52> tearoff = new PaintRequest52(aRequest);
  tearoff.forget(reinterpret_cast<nsIDOMPaintRequest**>(aResult));
  return NS_OK;
}

}  // namespace mozilla::dom
