/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

// Firefox 52's nsIDOMWindowUtils members on top of the 153 machinery.  The
// members both twins declare with the same signature live in
// nsDOMWindowUtils.cpp.

#include "nsDOMWindowUtils.h"

#include "js/Array.h"
#include "js/GCAPI.h"
#include "mozilla/MouseEvents.h"
#include "mozilla/PresShell.h"
#include "mozilla/TextEvents.h"
#include "mozilla/TouchEvents.h"
#include "mozilla/StyleSheet.h"
#include "mozilla/StyleSheetInlines.h"
#include "mozilla/dom/BrowsingContext.h"
#include "mozilla/dom/DOMRect.h"
#include "mozilla/dom/Document.h"
#include "mozilla/dom/Element.h"
#include "mozilla/dom/Event.h"
#include "mozilla/dom/EventTarget.h"
#include "mozilla/dom/FunctionBinding.h"
#include "mozilla/dom/File.h"
#include "mozilla/dom/KeyboardEventBinding.h"
#include "mozilla/dom/MouseEventBinding.h"
#include "mozilla/dom/NodeList.h"
#include "mozilla/dom/Text.h"
#include "mozilla/dom/Touch.h"
#include "mozilla/dom/WindowBinding.h"
#include "nsContentUtils.h"
#include "nsFocusManager.h"
#include "nsGlobalWindowInner.h"
#include "nsGlobalWindowOuter.h"
#include "nsICSSLoaderObserver.h"
#include "nsIDOMClientRect.h"
#include "nsIDOMElement.h"
#include "nsIDOMEvent.h"
#include "nsIDOMEventTarget.h"
#include "nsIDOMHTMLCanvasElement.h"
#include "nsIDOMNode.h"
#include "nsIDOMNodeList.h"
#include "nsIDOMStyleSheet.h"
#include "nsIDOMWindow.h"
#include "nsIFrame.h"
#include "nsIObserver.h"
#include "nsIPreloadedStyleSheet.h"
#include "nsIWidget.h"
#include "nsLayoutUtils.h"
#include "nsPIDOMWindow.h"
#include "nsPresContext.h"
#include "nsQueryObject.h"
#include "nsTHashSet.h"
#include "prinrval.h"

using namespace mozilla;
using namespace mozilla::dom;

using WU153 = nsIDOMWindowUtils153;

/******************************************************************************
 * nsTranslationNodeList
 ******************************************************************************/

NS_IMPL_ISUPPORTS(nsTranslationNodeList, nsITranslationNodeList)

nsTranslationNodeList::~nsTranslationNodeList() = default;

NS_IMETHODIMP
nsTranslationNodeList::Item(uint32_t aIndex, nsIDOMNode** aRetVal) {
  NS_ENSURE_ARG_POINTER(aRetVal);
  *aRetVal = nullptr;
  if (aIndex >= mNodes.Length()) {
    return NS_OK;
  }
  nsCOMPtr<nsIDOMNode> node = do_QueryInterface(mNodes[aIndex]);
  node.forget(aRetVal);
  return NS_OK;
}

NS_IMETHODIMP
nsTranslationNodeList::IsTranslationRootAtIndex(uint32_t aIndex,
                                                bool* aRetVal) {
  NS_ENSURE_ARG_POINTER(aRetVal);
  if (aIndex >= mNodeIsRoot.Length()) {
    *aRetVal = false;
    return NS_OK;
  }
  *aRetVal = mNodeIsRoot[aIndex];
  return NS_OK;
}

NS_IMETHODIMP
nsTranslationNodeList::GetLength(uint32_t* aRetVal) {
  NS_ENSURE_ARG_POINTER(aRetVal);
  *aRetVal = mNodes.Length();
  return NS_OK;
}

/******************************************************************************
 * Helpers
 ******************************************************************************/

namespace {

// Notifies a 52 nsIObserver with the 52 widget topic when a synthesized
// native event has been dispatched.
class ObserverCallback52 final : public nsISynthesizedEventCallback {
 public:
  NS_DECL_ISUPPORTS

  ObserverCallback52(nsIObserver* aObserver, const char* aTopic)
      : mObserver(aObserver), mTopic(aTopic) {}

  NS_IMETHOD OnCompleteDispatch() override {
    if (mObserver) {
      mObserver->Observe(nullptr, mTopic, nullptr);
    }
    return NS_OK;
  }

 private:
  ~ObserverCallback52() = default;

  nsCOMPtr<nsIObserver> mObserver;
  const char* mTopic;
};

NS_IMPL_ISUPPORTS(ObserverCallback52, nsISynthesizedEventCallback)

already_AddRefed<nsISynthesizedEventCallback> WrapObserver(
    nsIObserver* aObserver, const char* aTopic) {
  if (!aObserver) {
    return nullptr;
  }
  RefPtr<ObserverCallback52> callback =
      new ObserverCallback52(aObserver, aTopic);
  return callback.forget();
}

already_AddRefed<Element> ToElement(nsISupports* aElement) {
  nsCOMPtr<Element> element = do_QueryInterface(aElement);
  return element.forget();
}

already_AddRefed<nsINode> ToNode(nsISupports* aNode) {
  nsCOMPtr<nsINode> node = do_QueryInterface(aNode);
  return node.forget();
}

}  // namespace

/******************************************************************************
 * Firefox 52 members
 ******************************************************************************/

NS_IMETHODIMP
nsDOMWindowUtils::GetCursorType(int16_t* aCursor) {
  // 153's widgets keep their cursor private.
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP
nsDOMWindowUtils::Redraw(uint32_t aCount, uint32_t* aDurationOut) {
  if (aCount == 0) {
    aCount = 1;
  }

  if (PresShell* presShell = GetPresShell()) {
    nsIFrame* rootFrame = presShell->GetRootFrame();
    if (rootFrame) {
      PRIntervalTime iStart = PR_IntervalNow();
      for (uint32_t i = 0; i < aCount; i++) {
        rootFrame->InvalidateFrame();
      }
      *aDurationOut = PR_IntervalToMilliseconds(PR_IntervalNow() - iStart);
      return NS_OK;
    }
  }
  return NS_ERROR_FAILURE;
}

NS_IMETHODIMP
nsDOMWindowUtils::GetContentViewerSize(uint32_t* aDisplayWidth,
                                       uint32_t* aDisplayHeight) {
  return GetDocumentViewerSize(aDisplayWidth, aDisplayHeight);
}

NS_IMETHODIMP
nsDOMWindowUtils::SetDisplayPortForElement(float aXPx, float aYPx,
                                           float aWidthPx, float aHeightPx,
                                           nsIDOMElement* aElement,
                                           uint32_t aPriority) {
  RefPtr<Element> element = ToElement(aElement);
  if (!element) {
    return NS_ERROR_INVALID_ARG;
  }
  return SetDisplayPortForElement(aXPx, aYPx, aWidthPx, aHeightPx, element,
                                  aPriority);
}

NS_IMETHODIMP
nsDOMWindowUtils::SetDisplayPortMarginsForElement(
    float aLeftMargin, float aTopMargin, float aRightMargin,
    float aBottomMargin, nsIDOMElement* aElement, uint32_t aPriority) {
  RefPtr<Element> element = ToElement(aElement);
  if (!element) {
    return NS_ERROR_INVALID_ARG;
  }
  return SetDisplayPortMarginsForElement(aLeftMargin, aTopMargin, aRightMargin,
                                         aBottomMargin, element, aPriority);
}

NS_IMETHODIMP
nsDOMWindowUtils::SetDisplayPortBaseForElement(int32_t aX, int32_t aY,
                                               int32_t aWidth, int32_t aHeight,
                                               nsIDOMElement* aElement) {
  RefPtr<Element> element = ToElement(aElement);
  if (!element) {
    return NS_ERROR_INVALID_ARG;
  }
  return SetDisplayPortBaseForElement(aX, aY, aWidth, aHeight, element);
}

NS_IMETHODIMP
nsDOMWindowUtils::SetResolution(float aResolution) {
  // 153 only sets the resolution together with the scale-to resolution.
  return SetResolutionAndScaleTo(aResolution);
}

NS_IMETHODIMP
nsDOMWindowUtils::GetIsResolutionSet(bool* aIsResolutionSet) {
  // 153's PresShell no longer tells whether a resolution was ever set.
  return NS_ERROR_NOT_IMPLEMENTED;
}

MOZ_CAN_RUN_SCRIPT_BOUNDARY static nsresult SendMouseEvent52(PresShell* aPresShell, nsIWidget* aWidget,
                                 const nsPoint& aOffset,
                                 const nsAString& aType, float aX, float aY,
                                 int32_t aButton, int32_t aClickCount,
                                 int32_t aModifiers,
                                 bool aIgnoreRootScrollFrame, float aPressure,
                                 uint16_t aInputSourceArg, bool aToWindow,
                                 bool aIsDOMEventSynthesized,
                                 bool aIsWidgetEventSynthesized,
                                 int32_t aButtons, bool* aPreventDefault) {
  if (!aPresShell || !aWidget) {
    return NS_ERROR_FAILURE;
  }

  SynthesizeMouseEventData data;
  data.mButton = aButton;
  if (aButtons != nsIDOMWindowUtils::MOUSE_BUTTONS_NOT_SPECIFIED) {
    data.mButtons.Construct(aButtons);
  }
  data.mClickCount.Construct(aClickCount);
  data.mInputSource = aInputSourceArg == MouseEvent_Binding::MOZ_SOURCE_UNKNOWN
                          ? MouseEvent_Binding::MOZ_SOURCE_MOUSE
                          : aInputSourceArg;
  data.mModifiers = aModifiers;
  data.mPressure.Construct(aPressure);

  SynthesizeMouseEventOptions options;
  options.mToWindow = aToWindow;
  options.mIsDOMEventSynthesized = aIsDOMEventSynthesized;
  options.mIsWidgetEventSynthesized = aIsWidgetEventSynthesized;
  options.mIgnoreRootScrollFrame = aIgnoreRootScrollFrame;

  LayoutDeviceIntPoint refPoint = nsContentUtils::ToWidgetPoint(
      CSSPoint(aX, aY), aOffset, aPresShell->GetPresContext());
  RefPtr<PresShell> presShell = aPresShell;
  nsCOMPtr<nsIWidget> widget = aWidget;
  Optional<OwningNonNull<VoidFunction>> noCallback;
  auto result = nsContentUtils::SynthesizeMouseEvent(
      presShell, widget, aType, refPoint, data, options, noCallback);
  if (result.isErr()) {
    return result.unwrapErr();
  }
  if (aPreventDefault) {
    *aPreventDefault = result.unwrap();
  }
  return NS_OK;
}

NS_IMETHODIMP
nsDOMWindowUtils::SendMouseEvent(const nsAString& aType, float aX, float aY,
                                 int32_t aButton, int32_t aClickCount,
                                 int32_t aModifiers,
                                 bool aIgnoreRootScrollFrame, float aPressure,
                                 uint16_t aInputSourceArg,
                                 bool aIsDOMEventSynthesized,
                                 bool aIsWidgetEventSynthesized,
                                 int32_t aButtons, uint8_t aOptionalArgCount,
                                 bool* aPreventDefault) {
  nsPoint offset;
  nsCOMPtr<nsIWidget> widget = GetWidget(&offset);
  RefPtr<PresShell> presShell = GetPresShell();
  return SendMouseEvent52(
      presShell, widget, offset, aType, aX, aY, aButton, aClickCount,
      aModifiers, aIgnoreRootScrollFrame, aPressure, aInputSourceArg, false,
      aOptionalArgCount >= 4 ? aIsDOMEventSynthesized : true,
      aOptionalArgCount >= 5 ? aIsWidgetEventSynthesized : false,
      aOptionalArgCount >= 6 ? aButtons
                             : nsIDOMWindowUtils::MOUSE_BUTTONS_NOT_SPECIFIED,
      aPreventDefault);
}

NS_IMETHODIMP
nsDOMWindowUtils::SendMouseEventToWindow(
    const nsAString& aType, float aX, float aY, int32_t aButton,
    int32_t aClickCount, int32_t aModifiers, bool aIgnoreRootScrollFrame,
    float aPressure, uint16_t aInputSourceArg, bool aIsDOMEventSynthesized,
    bool aIsWidgetEventSynthesized, int32_t aButtons,
    uint8_t aOptionalArgCount) {
  nsPoint offset;
  nsCOMPtr<nsIWidget> widget = GetWidget(&offset);
  RefPtr<PresShell> presShell = GetPresShell();
  return SendMouseEvent52(
      presShell, widget, offset, aType, aX, aY, aButton, aClickCount,
      aModifiers, aIgnoreRootScrollFrame, aPressure, aInputSourceArg, true,
      aOptionalArgCount >= 4 ? aIsDOMEventSynthesized : true,
      aOptionalArgCount >= 5 ? aIsWidgetEventSynthesized : false,
      aOptionalArgCount >= 6 ? aButtons
                             : nsIDOMWindowUtils::MOUSE_BUTTONS_NOT_SPECIFIED,
      nullptr);
}

MOZ_CAN_RUN_SCRIPT_BOUNDARY static nsresult SendPointerEvent52(
    PresShell* aPresShell, nsIWidget* aWidget, const nsPoint& aOffset,
    const nsAString& aType, float aX, float aY, int32_t aButton,
    int32_t aClickCount, int32_t aModifiers, bool aIgnoreRootScrollFrame,
    float aPressure, uint16_t aInputSourceArg, int32_t aPointerId,
    int32_t aWidth, int32_t aHeight, int32_t aTiltX, int32_t aTiltY,
    bool aIsPrimary, bool aIsSynthesized, uint8_t aOptionalArgCount,
    bool aToWindow, bool* aPreventDefault) {
  if (!aPresShell || !aWidget) {
    return NS_ERROR_FAILURE;
  }

  EventMessage msg;
  if (aType.EqualsLiteral("pointerdown")) {
    msg = ePointerDown;
  } else if (aType.EqualsLiteral("pointerup")) {
    msg = ePointerUp;
  } else if (aType.EqualsLiteral("pointermove")) {
    msg = ePointerMove;
  } else if (aType.EqualsLiteral("pointerover")) {
    msg = ePointerOver;
  } else if (aType.EqualsLiteral("pointerout")) {
    msg = ePointerOut;
  } else {
    return NS_ERROR_FAILURE;
  }

  if (aInputSourceArg == MouseEvent_Binding::MOZ_SOURCE_UNKNOWN) {
    aInputSourceArg = MouseEvent_Binding::MOZ_SOURCE_MOUSE;
  }

  WidgetPointerEvent event(true, msg, aWidget);
  event.mModifiers = nsContentUtils::GetWidgetModifiers(aModifiers);
  event.mButton = aButton;
  event.mButtons = nsContentUtils::GetButtonsFlagForButton(aButton);
  event.mPressure = aPressure;
  event.mInputSource = aInputSourceArg;
  event.pointerId = aPointerId;
  event.mWidth = aWidth;
  event.mHeight = aHeight;
  event.mTilt = Some(WidgetPointerHelper::Tilt{aTiltX, aTiltY});
  event.mIsPrimary =
      (MouseEvent_Binding::MOZ_SOURCE_MOUSE == aInputSourceArg) ? true
                                                                : aIsPrimary;
  event.mClickCount = aClickCount;
  event.mFlags.mIsSynthesizedForTests =
      aOptionalArgCount >= 10 ? aIsSynthesized : true;

  nsPresContext* presContext = aPresShell->GetPresContext();
  if (!presContext) {
    return NS_ERROR_FAILURE;
  }

  event.mRefPoint =
      nsContentUtils::ToWidgetPoint(CSSPoint(aX, aY), aOffset, presContext);
  event.mIgnoreRootScrollFrame = aIgnoreRootScrollFrame;

  nsEventStatus status = nsEventStatus_eIgnore;
  if (aToWindow) {
    RefPtr<PresShell> presShell = aPresShell;
    return presShell->HandleEvent(presShell->GetRootFrame(), &event, false,
                                  &status);
  }
  status = aWidget->DispatchEvent(&event);
  nsresult rv = NS_OK;
  if (aPreventDefault) {
    *aPreventDefault = (status == nsEventStatus_eConsumeNoDefault);
  }
  return rv;
}

NS_IMETHODIMP
nsDOMWindowUtils::SendPointerEvent(
    const nsAString& aType, float aX, float aY, int32_t aButton,
    int32_t aClickCount, int32_t aModifiers, bool aIgnoreRootScrollFrame,
    float aPressure, uint16_t aInputSourceArg, int32_t aPointerId,
    int32_t aWidth, int32_t aHeight, int32_t aTiltX, int32_t aTiltY,
    bool aIsPrimary, bool aIsSynthesized, uint8_t aOptionalArgCount,
    bool* aPreventDefault) {
  nsPoint offset;
  nsCOMPtr<nsIWidget> widget = GetWidget(&offset);
  RefPtr<PresShell> presShell = GetPresShell();
  return SendPointerEvent52(presShell, widget, offset, aType, aX, aY, aButton,
                            aClickCount, aModifiers, aIgnoreRootScrollFrame,
                            aPressure, aInputSourceArg, aPointerId, aWidth,
                            aHeight, aTiltX, aTiltY, aIsPrimary,
                            aIsSynthesized, aOptionalArgCount, false,
                            aPreventDefault);
}

NS_IMETHODIMP
nsDOMWindowUtils::SendPointerEventToWindow(
    const nsAString& aType, float aX, float aY, int32_t aButton,
    int32_t aClickCount, int32_t aModifiers, bool aIgnoreRootScrollFrame,
    float aPressure, uint16_t aInputSourceArg, int32_t aPointerId,
    int32_t aWidth, int32_t aHeight, int32_t aTiltX, int32_t aTiltY,
    bool aIsPrimary, bool aIsSynthesized, uint8_t aOptionalArgCount) {
  nsPoint offset;
  nsCOMPtr<nsIWidget> widget = GetWidget(&offset);
  RefPtr<PresShell> presShell = GetPresShell();
  return SendPointerEvent52(presShell, widget, offset, aType, aX, aY, aButton,
                            aClickCount, aModifiers, aIgnoreRootScrollFrame,
                            aPressure, aInputSourceArg, aPointerId, aWidth,
                            aHeight, aTiltX, aTiltY, aIsPrimary,
                            aIsSynthesized, aOptionalArgCount, true, nullptr);
}

MOZ_CAN_RUN_SCRIPT_BOUNDARY static nsresult SendTouchEvent52(
    nsPresContext* aPresContext, nsIWidget* aWidget, const nsPoint& aOffset,
    const nsAString& aType, uint32_t* aIdentifiers, int32_t* aXs,
    int32_t* aYs, uint32_t* aRxs, uint32_t* aRys, float* aRotationAngles,
    float* aForces, uint32_t aCount, int32_t aModifiers, bool aToWindow,
    bool* aPreventDefault) {
  if (!aWidget) {
    return NS_ERROR_NULL_POINTER;
  }
  if (!aPresContext) {
    return NS_ERROR_FAILURE;
  }

  nsTArray<SynthesizeTouchEventData> touches(aCount);
  for (uint32_t i = 0; i < aCount; ++i) {
    SynthesizeTouchEventData* touch = touches.AppendElement();
    touch->mIdentifier = aIdentifiers[i];
    touch->mOffsetX = aXs[i];
    touch->mOffsetY = aYs[i];
    touch->mRadiiX = aRxs[i];
    touch->mRadiiY = aRys[i];
    touch->mRotationAngle = aRotationAngles[i];
    touch->mPressure.Construct(aForces[i]);
  }

  SynthesizeTouchEventOptions options;
  options.mToWindow = aToWindow;

  RefPtr<nsPresContext> presContext = aPresContext;
  nsCOMPtr<nsIWidget> widget = aWidget;
  Optional<OwningNonNull<VoidFunction>> noCallback;
  auto result = nsContentUtils::SynthesizeTouchEvent(
      presContext, widget, aOffset, aType, touches, aModifiers, options,
      noCallback);
  if (result.isErr()) {
    return result.unwrapErr();
  }
  if (aPreventDefault) {
    *aPreventDefault = result.unwrap();
  }
  return NS_OK;
}

NS_IMETHODIMP
nsDOMWindowUtils::SendTouchEvent(const nsAString& aType,
                                 uint32_t* aIdentifiers, int32_t* aXs,
                                 int32_t* aYs, uint32_t* aRxs, uint32_t* aRys,
                                 float* aRotationAngles, float* aForces,
                                 uint32_t aCount, int32_t aModifiers,
                                 bool aIgnoreRootScrollFrame,
                                 bool* aPreventDefault) {
  nsPoint offset;
  nsCOMPtr<nsIWidget> widget = GetWidget(&offset);
  return SendTouchEvent52(GetPresContext(), widget, offset, aType,
                          aIdentifiers, aXs, aYs, aRxs, aRys, aRotationAngles,
                          aForces, aCount, aModifiers, false, aPreventDefault);
}

NS_IMETHODIMP
nsDOMWindowUtils::SendTouchEventToWindow(
    const nsAString& aType, uint32_t* aIdentifiers, int32_t* aXs,
    int32_t* aYs, uint32_t* aRxs, uint32_t* aRys, float* aRotationAngles,
    float* aForces, uint32_t aCount, int32_t aModifiers,
    bool aIgnoreRootScrollFrame, bool* aPreventDefault) {
  nsPoint offset;
  nsCOMPtr<nsIWidget> widget = GetWidget(&offset);
  return SendTouchEvent52(GetPresContext(), widget, offset, aType,
                          aIdentifiers, aXs, aYs, aRxs, aRys, aRotationAngles,
                          aForces, aCount, aModifiers, true, aPreventDefault);
}

NS_IMETHODIMP
nsDOMWindowUtils::SendWheelEvent(float aX, float aY, double aDeltaX,
                                 double aDeltaY, double aDeltaZ,
                                 uint32_t aDeltaMode, int32_t aModifiers,
                                 int32_t aLineOrPageDeltaX,
                                 int32_t aLineOrPageDeltaY,
                                 uint32_t aOptions) {
  // 52 had no asynchronous wheel events; its option bits are otherwise the
  // same as 153's.
  return SendWheelEvent(aX, aY, aDeltaX, aDeltaY, aDeltaZ, aDeltaMode,
                        aModifiers, aLineOrPageDeltaX, aLineOrPageDeltaY,
                        aOptions & ~WU153::WHEEL_EVENT_ASYNC_ENABLED, nullptr);
}

NS_IMETHODIMP
nsDOMWindowUtils::SendKeyEvent(const nsAString& aType, int32_t aKeyCode,
                               int32_t aCharCode, int32_t aModifiers,
                               uint32_t aAdditionalFlags,
                               bool* aDefaultActionTaken) {
  nsCOMPtr<nsIWidget> widget = GetWidget();
  if (!widget) {
    return NS_ERROR_FAILURE;
  }

  EventMessage msg;
  if (aType.EqualsLiteral("keydown")) {
    msg = eKeyDown;
  } else if (aType.EqualsLiteral("keyup")) {
    msg = eKeyUp;
  } else if (aType.EqualsLiteral("keypress")) {
    msg = eKeyPress;
  } else {
    return NS_ERROR_FAILURE;
  }

  WidgetKeyboardEvent event(true, msg, widget);
  event.mModifiers = nsContentUtils::GetWidgetModifiers(aModifiers);

  if (msg == eKeyPress) {
    event.mKeyCode = aCharCode ? 0 : aKeyCode;
    event.mCharCode = aCharCode;
  } else {
    event.mKeyCode = aKeyCode;
    event.mCharCode = 0;
  }

  uint32_t locationFlag =
      (aAdditionalFlags & (nsIDOMWindowUtils::KEY_FLAG_LOCATION_STANDARD |
                           nsIDOMWindowUtils::KEY_FLAG_LOCATION_LEFT |
                           nsIDOMWindowUtils::KEY_FLAG_LOCATION_RIGHT |
                           nsIDOMWindowUtils::KEY_FLAG_LOCATION_NUMPAD));
  switch (locationFlag) {
    case nsIDOMWindowUtils::KEY_FLAG_LOCATION_STANDARD:
      event.mLocation = KeyboardEvent_Binding::DOM_KEY_LOCATION_STANDARD;
      break;
    case nsIDOMWindowUtils::KEY_FLAG_LOCATION_LEFT:
      event.mLocation = KeyboardEvent_Binding::DOM_KEY_LOCATION_LEFT;
      break;
    case nsIDOMWindowUtils::KEY_FLAG_LOCATION_RIGHT:
      event.mLocation = KeyboardEvent_Binding::DOM_KEY_LOCATION_RIGHT;
      break;
    case nsIDOMWindowUtils::KEY_FLAG_LOCATION_NUMPAD:
      event.mLocation = KeyboardEvent_Binding::DOM_KEY_LOCATION_NUMPAD;
      break;
    default:
      if (locationFlag != 0) {
        return NS_ERROR_INVALID_ARG;
      }
      // If location flag isn't set, choose the location from keycode.
      switch (aKeyCode) {
        case KeyboardEvent_Binding::DOM_VK_NUMPAD0:
        case KeyboardEvent_Binding::DOM_VK_NUMPAD1:
        case KeyboardEvent_Binding::DOM_VK_NUMPAD2:
        case KeyboardEvent_Binding::DOM_VK_NUMPAD3:
        case KeyboardEvent_Binding::DOM_VK_NUMPAD4:
        case KeyboardEvent_Binding::DOM_VK_NUMPAD5:
        case KeyboardEvent_Binding::DOM_VK_NUMPAD6:
        case KeyboardEvent_Binding::DOM_VK_NUMPAD7:
        case KeyboardEvent_Binding::DOM_VK_NUMPAD8:
        case KeyboardEvent_Binding::DOM_VK_NUMPAD9:
        case KeyboardEvent_Binding::DOM_VK_MULTIPLY:
        case KeyboardEvent_Binding::DOM_VK_ADD:
        case KeyboardEvent_Binding::DOM_VK_SEPARATOR:
        case KeyboardEvent_Binding::DOM_VK_SUBTRACT:
        case KeyboardEvent_Binding::DOM_VK_DECIMAL:
        case KeyboardEvent_Binding::DOM_VK_DIVIDE:
          event.mLocation = KeyboardEvent_Binding::DOM_KEY_LOCATION_NUMPAD;
          break;
        case KeyboardEvent_Binding::DOM_VK_SHIFT:
        case KeyboardEvent_Binding::DOM_VK_CONTROL:
        case KeyboardEvent_Binding::DOM_VK_ALT:
        case KeyboardEvent_Binding::DOM_VK_META:
          event.mLocation = KeyboardEvent_Binding::DOM_KEY_LOCATION_LEFT;
          break;
        default:
          event.mLocation = KeyboardEvent_Binding::DOM_KEY_LOCATION_STANDARD;
          break;
      }
      break;
  }

  event.mRefPoint = LayoutDeviceIntPoint(0, 0);
  if (!(aAdditionalFlags &
        nsIDOMWindowUtils::KEY_FLAG_NOT_SYNTHESIZED_FOR_TESTS)) {
    event.mFlags.mIsSynthesizedForTests = true;
  }

  if (aAdditionalFlags & nsIDOMWindowUtils::KEY_FLAG_PREVENT_DEFAULT) {
    event.PreventDefaultBeforeDispatch(CrossProcessForwarding::eAllow);
  }

  nsEventStatus status = widget->DispatchEvent(&event);

  *aDefaultActionTaken = (status != nsEventStatus_eConsumeNoDefault);
  return NS_OK;
}

NS_IMETHODIMP
nsDOMWindowUtils::SendNativeKeyEvent(int32_t aNativeKeyboardLayout,
                                     int32_t aNativeKeyCode,
                                     int32_t aModifiers,
                                     const nsAString& aCharacters,
                                     const nsAString& aUnmodifiedCharacters,
                                     nsIObserver* aObserver) {
  // 52's native modifier bits are the ones 153 names NATIVE_MODIFIER_*.
  nsCOMPtr<nsISynthesizedEventCallback> callback =
      WrapObserver(aObserver, "keyevent");
  return SendNativeKeyEvent(aNativeKeyboardLayout, aNativeKeyCode,
                            static_cast<uint32_t>(aModifiers), aCharacters,
                            aUnmodifiedCharacters, callback);
}

// Translates 52's platform-native mouse message into 153's abstract message
// and button.  Returns false for messages 153 cannot synthesize.
static bool ToNativeMouseMessage153(int32_t aNativeMessage,
                                    uint32_t* aMessage, int16_t* aButton) {
  *aButton = MouseButton::ePrimary;
#if defined(XP_WIN)
  // 52 passed MOUSEEVENTF_* flags to SendInput.
  switch (aNativeMessage) {
    case 0x0001:  // MOUSEEVENTF_MOVE
      *aMessage = WU153::NATIVE_MOUSE_MESSAGE_MOVE;
      return true;
    case 0x0002:  // MOUSEEVENTF_LEFTDOWN
      *aMessage = WU153::NATIVE_MOUSE_MESSAGE_BUTTON_DOWN;
      return true;
    case 0x0004:  // MOUSEEVENTF_LEFTUP
      *aMessage = WU153::NATIVE_MOUSE_MESSAGE_BUTTON_UP;
      return true;
    case 0x0008:  // MOUSEEVENTF_RIGHTDOWN
      *aMessage = WU153::NATIVE_MOUSE_MESSAGE_BUTTON_DOWN;
      *aButton = MouseButton::eSecondary;
      return true;
    case 0x0010:  // MOUSEEVENTF_RIGHTUP
      *aMessage = WU153::NATIVE_MOUSE_MESSAGE_BUTTON_UP;
      *aButton = MouseButton::eSecondary;
      return true;
    case 0x0020:  // MOUSEEVENTF_MIDDLEDOWN
      *aMessage = WU153::NATIVE_MOUSE_MESSAGE_BUTTON_DOWN;
      *aButton = MouseButton::eMiddle;
      return true;
    case 0x0040:  // MOUSEEVENTF_MIDDLEUP
      *aMessage = WU153::NATIVE_MOUSE_MESSAGE_BUTTON_UP;
      *aButton = MouseButton::eMiddle;
      return true;
  }
  return false;
#elif defined(XP_MACOSX)
  // 52 passed NSEventType values.
  switch (aNativeMessage) {
    case 1:  // NSLeftMouseDown
      *aMessage = WU153::NATIVE_MOUSE_MESSAGE_BUTTON_DOWN;
      return true;
    case 2:  // NSLeftMouseUp
      *aMessage = WU153::NATIVE_MOUSE_MESSAGE_BUTTON_UP;
      return true;
    case 3:  // NSRightMouseDown
      *aMessage = WU153::NATIVE_MOUSE_MESSAGE_BUTTON_DOWN;
      *aButton = MouseButton::eSecondary;
      return true;
    case 4:  // NSRightMouseUp
      *aMessage = WU153::NATIVE_MOUSE_MESSAGE_BUTTON_UP;
      *aButton = MouseButton::eSecondary;
      return true;
    case 5:  // NSMouseMoved
    case 6:  // NSLeftMouseDragged
    case 7:  // NSRightMouseDragged
    case 27:  // NSOtherMouseDragged
      *aMessage = WU153::NATIVE_MOUSE_MESSAGE_MOVE;
      return true;
    case 8:  // NSMouseEntered
      *aMessage = WU153::NATIVE_MOUSE_MESSAGE_ENTER_WINDOW;
      return true;
    case 9:  // NSMouseExited
      *aMessage = WU153::NATIVE_MOUSE_MESSAGE_LEAVE_WINDOW;
      return true;
    case 25:  // NSOtherMouseDown
      *aMessage = WU153::NATIVE_MOUSE_MESSAGE_BUTTON_DOWN;
      *aButton = MouseButton::eMiddle;
      return true;
    case 26:  // NSOtherMouseUp
      *aMessage = WU153::NATIVE_MOUSE_MESSAGE_BUTTON_UP;
      *aButton = MouseButton::eMiddle;
      return true;
  }
  return false;
#elif defined(MOZ_WIDGET_GTK)
  // 52 passed GdkEventType values and always used button 1.
  switch (aNativeMessage) {
    case 3:  // GDK_MOTION_NOTIFY
      *aMessage = WU153::NATIVE_MOUSE_MESSAGE_MOVE;
      return true;
    case 4:  // GDK_BUTTON_PRESS
      *aMessage = WU153::NATIVE_MOUSE_MESSAGE_BUTTON_DOWN;
      return true;
    case 7:  // GDK_BUTTON_RELEASE
      *aMessage = WU153::NATIVE_MOUSE_MESSAGE_BUTTON_UP;
      return true;
  }
  return false;
#else
  return false;
#endif
}

NS_IMETHODIMP
nsDOMWindowUtils::SendNativeMouseEvent(int32_t aScreenX, int32_t aScreenY,
                                       int32_t aNativeMessage,
                                       int32_t aModifierFlags,
                                       nsIDOMElement* aElement,
                                       nsIObserver* aObserver) {
  uint32_t message;
  int16_t button;
  if (!ToNativeMouseMessage153(aNativeMessage, &message, &button)) {
    return NS_ERROR_NOT_IMPLEMENTED;
  }
  RefPtr<Element> element = ToElement(aElement);
  nsCOMPtr<nsISynthesizedEventCallback> callback =
      WrapObserver(aObserver, "mouseevent");
  // 52's widgets ignored the modifiers of synthesized native mouse events.
  return SendNativeMouseEvent(aScreenX, aScreenY, message, button, 0, element,
                              callback);
}

NS_IMETHODIMP
nsDOMWindowUtils::SendNativeMouseMove(int32_t aScreenX, int32_t aScreenY,
                                      nsIDOMElement* aElement,
                                      nsIObserver* aObserver) {
  RefPtr<Element> element = ToElement(aElement);
  nsCOMPtr<nsISynthesizedEventCallback> callback =
      WrapObserver(aObserver, "mousemove");
  return SendNativeMouseEvent(aScreenX, aScreenY,
                              WU153::NATIVE_MOUSE_MESSAGE_MOVE,
                              MouseButton::ePrimary, 0, element, callback);
}

NS_IMETHODIMP
nsDOMWindowUtils::SendNativeMouseScrollEvent(
    int32_t aScreenX, int32_t aScreenY, uint32_t aNativeMessage,
    double aDeltaX, double aDeltaY, double aDeltaZ, uint32_t aModifierFlags,
    uint32_t aAdditionalFlags, nsIDOMElement* aElement,
    nsIObserver* aObserver) {
  RefPtr<Element> element = ToElement(aElement);
  nsCOMPtr<nsISynthesizedEventCallback> callback =
      WrapObserver(aObserver, "mousescrollevent");
  return SendNativeMouseScrollEvent(aScreenX, aScreenY, aNativeMessage,
                                    aDeltaX, aDeltaY, aDeltaZ, aModifierFlags,
                                    aAdditionalFlags, element, callback);
}

NS_IMETHODIMP
nsDOMWindowUtils::SendNativeTouchPoint(uint32_t aPointerId,
                                       uint32_t aTouchState, int32_t aScreenX,
                                       int32_t aScreenY, double aPressure,
                                       uint32_t aOrientation,
                                       nsIObserver* aObserver) {
  nsCOMPtr<nsISynthesizedEventCallback> callback =
      WrapObserver(aObserver, "touchpoint");
  return SendNativeTouchPoint(aPointerId, aTouchState, aScreenX, aScreenY,
                              aPressure, aOrientation, callback, nullptr);
}

NS_IMETHODIMP
nsDOMWindowUtils::SendNativeTouchTap(int32_t aScreenX, int32_t aScreenY,
                                     bool aLongTap, nsIObserver* aObserver) {
  nsCOMPtr<nsISynthesizedEventCallback> callback =
      WrapObserver(aObserver, "touchtap");
  return SendNativeTouchTap(aScreenX, aScreenY, aLongTap, callback);
}

NS_IMETHODIMP
nsDOMWindowUtils::ClearNativeTouchSequence(nsIObserver* aObserver) {
  // 153's widgets have no way to cancel a synthesized touch sequence.
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP
nsDOMWindowUtils::Focus(nsIDOMElement* aElement) {
  nsCOMPtr<nsPIDOMWindowOuter> window = do_QueryReferent(mWindow);
  RefPtr<nsFocusManager> fm = nsFocusManager::GetFocusManager();
  if (fm) {
    if (aElement) {
      RefPtr<Element> element = ToElement(aElement);
      NS_ENSURE_ARG(element);
      fm->SetFocus(element, 0);
    } else {
      fm->ClearFocus(window);
    }
  }
  return NS_OK;
}

NS_IMETHODIMP
nsDOMWindowUtils::GarbageCollect(nsICycleCollectorListener* aListener,
                                 int32_t aExtraForgetSkippableCalls) {
  // 153's cycle collector takes no extra forget-skippable passes.
  return GarbageCollect(aListener);
}

NS_IMETHODIMP
nsDOMWindowUtils::CycleCollect(nsICycleCollectorListener* aListener,
                               int32_t aExtraForgetSkippableCalls) {
  return CycleCollect(aListener);
}

NS_IMETHODIMP
nsDOMWindowUtils::RunNextCollectorTimer() {
  return RunNextCollectorTimer(""_ns);
}

NS_IMETHODIMP
nsDOMWindowUtils::ElementFromPoint(float aX, float aY,
                                   bool aIgnoreRootScrollFrame,
                                   bool aFlushLayout, nsIDOMElement** aReturn) {
  RefPtr<Element> element;
  nsresult rv = ElementFromPoint(aX, aY, aIgnoreRootScrollFrame, aFlushLayout,
                                 getter_AddRefs(element));
  NS_ENSURE_SUCCESS(rv, rv);
  nsCOMPtr<nsIDOMElement> retval = do_QueryInterface(element);
  retval.forget(aReturn);
  return NS_OK;
}

NS_IMETHODIMP
nsDOMWindowUtils::NodesFromRect(float aX, float aY, float aTopSize,
                                float aRightSize, float aBottomSize,
                                float aLeftSize, bool aIgnoreRootScrollFrame,
                                bool aFlushLayout, nsIDOMNodeList** aReturn) {
  RefPtr<NodeList> list;
  nsresult rv = NodesFromRect(aX, aY, aTopSize, aRightSize, aBottomSize,
                              aLeftSize, aIgnoreRootScrollFrame, aFlushLayout,
                              false, 0.0f, getter_AddRefs(list));
  NS_ENSURE_SUCCESS(rv, rv);
  nsCOMPtr<nsIDOMNodeList> retval = do_QueryInterface(list);
  NS_ENSURE_STATE(retval);
  retval.forget(aReturn);
  return NS_OK;
}

NS_IMETHODIMP
nsDOMWindowUtils::GetTranslationNodes(nsIDOMNode* aRoot,
                                      nsITranslationNodeList** aRetVal) {
  NS_ENSURE_ARG_POINTER(aRetVal);
  nsCOMPtr<nsINode> rootNode = ToNode(aRoot);
  nsCOMPtr<nsIContent> root = nsIContent::FromNodeOrNull(rootNode);
  NS_ENSURE_STATE(root);
  RefPtr<Document> doc = GetDocument();
  NS_ENSURE_STATE(doc);

  if (root->OwnerDoc() != doc) {
    return NS_ERROR_DOM_WRONG_DOCUMENT_ERR;
  }

  nsTHashSet<nsIContent*> translationNodesHash(500);
  RefPtr<nsTranslationNodeList> list = new nsTranslationNodeList;

  uint32_t limit = 15000;

  // We begin iteration with content->GetNextNode because we want to explictly
  // skip the root tag from being a translation node.
  nsIContent* content = root;
  while ((limit > 0) && (content = content->GetNextNode(root))) {
    if (!content->IsHTMLElement()) {
      continue;
    }

    // Skip elements that usually contain non-translatable text content.
    if (content->IsAnyOfHTMLElements(nsGkAtoms::script, nsGkAtoms::iframe,
                                     nsGkAtoms::frameset, nsGkAtoms::frame,
                                     nsGkAtoms::code, nsGkAtoms::noscript,
                                     nsGkAtoms::style)) {
      continue;
    }

    // An element is a translation node if it contains at least one text node
    // that has meaningful data for translation.
    for (nsIContent* child = content->GetFirstChild(); child;
         child = child->GetNextSibling()) {
      Text* text = Text::FromNode(child);
      if (text && text->HasTextForTranslation()) {
        translationNodesHash.Insert(content);

        nsIFrame* frame = content->GetPrimaryFrame();
        bool isTranslationRoot = frame && frame->IsBlockFrameOrSubclass();
        if (!isTranslationRoot) {
          // If an element is not a block element, it still can be considered
          // a translation root if the parent of this element didn't make
          // into the list of nodes to be translated.
          nsIContent* parent = content->GetParent();
          isTranslationRoot =
              !parent || !translationNodesHash.Contains(parent);
        }

        list->AppendElement(content, isTranslationRoot);
        --limit;
        break;
      }
    }
  }

  list.forget(aRetVal);
  return NS_OK;
}

NS_IMETHODIMP
nsDOMWindowUtils::CompareCanvases(nsIDOMHTMLCanvasElement* aCanvas1,
                                  nsIDOMHTMLCanvasElement* aCanvas2,
                                  uint32_t* aMaxDifference,
                                  uint32_t* aRetVal) {
  return CompareCanvases(static_cast<nsISupports*>(aCanvas1),
                         static_cast<nsISupports*>(aCanvas2), aMaxDifference,
                         aRetVal);
}

NS_IMETHODIMP
nsDOMWindowUtils::ClearMozAfterPaintEvents() {
  // 153's pres context no longer queues MozAfterPaint invalidations.
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP
nsDOMWindowUtils::GetBoundsWithoutFlushing(nsIDOMElement* aElement,
                                           nsIDOMClientRect** aResult) {
  RefPtr<Element> element = ToElement(aElement);
  NS_ENSURE_ARG(element);
  RefPtr<DOMRect> rect;
  nsresult rv = GetBoundsWithoutFlushing(element, getter_AddRefs(rect));
  NS_ENSURE_SUCCESS(rv, rv);
  nsCOMPtr<nsIDOMClientRect> retval = do_QueryInterface(ToSupports(rect));
  retval.forget(aResult);
  return NS_OK;
}

NS_IMETHODIMP
nsDOMWindowUtils::GetRootBounds(nsIDOMClientRect** aResult) {
  RefPtr<DOMRect> rect;
  nsresult rv = GetRootBounds(getter_AddRefs(rect));
  NS_ENSURE_SUCCESS(rv, rv);
  nsCOMPtr<nsIDOMClientRect> retval = do_QueryInterface(ToSupports(rect));
  retval.forget(aResult);
  return NS_OK;
}

NS_IMETHODIMP
nsDOMWindowUtils::GetScreenPixelsPerCSSPixel(float* aScreenPixels) {
  nsCOMPtr<nsPIDOMWindowOuter> window = do_QueryReferent(mWindow);
  NS_ENSURE_TRUE(window, NS_ERROR_FAILURE);
  nsGlobalWindowInner* inner =
      nsGlobalWindowInner::Cast(window->GetCurrentInnerWindow());
  NS_ENSURE_TRUE(inner, NS_ERROR_FAILURE);
  IgnoredErrorResult rv;
  *aScreenPixels = inner->GetDevicePixelRatio(CallerType::System, rv);
  return rv.StealNSResult();
}

NS_IMETHODIMP
nsDOMWindowUtils::GetFullZoom(float* aFullZoom) {
  *aFullZoom = 1.0f;
  nsPresContext* presContext = GetPresContext();
  if (!presContext) {
    return NS_OK;
  }
  *aFullZoom = presContext->GetFullZoom();
  return NS_OK;
}

NS_IMETHODIMP
nsDOMWindowUtils::DispatchDOMEventViaPresShell(nsIDOMNode* aTarget,
                                               nsIDOMEvent* aEvent,
                                               bool aTrusted, bool* aRetVal) {
  RefPtr<Event> event = do_QueryObject(aEvent);
  NS_ENSURE_STATE(event);
  event->SetTrusted(aTrusted);
  WidgetEvent* internalEvent = event->WidgetEventPtr();
  NS_ENSURE_STATE(internalEvent);
  nsCOMPtr<nsINode> node = ToNode(aTarget);
  nsCOMPtr<nsIContent> content = nsIContent::FromNodeOrNull(node);
  NS_ENSURE_STATE(content);
  nsCOMPtr<nsPIDOMWindowOuter> window = do_QueryReferent(mWindow);
  if (content->OwnerDoc()->GetWindow() != window) {
    return NS_ERROR_DOM_HIERARCHY_REQUEST_ERR;
  }
  nsCOMPtr<Document> targetDoc = content->GetUncomposedDoc();
  NS_ENSURE_STATE(targetDoc);
  RefPtr<PresShell> targetPresShell = targetDoc->GetPresShell();
  NS_ENSURE_STATE(targetPresShell);

  targetDoc->FlushPendingNotifications(FlushType::Layout);

  nsEventStatus status = nsEventStatus_eIgnore;
  targetPresShell->HandleEventWithTarget(internalEvent, nullptr, content,
                                         &status);
  *aRetVal = (status != nsEventStatus_eConsumeNoDefault);
  return NS_OK;
}

NS_IMETHODIMP
nsDOMWindowUtils::DispatchEventToChromeOnly(nsIDOMEventTarget* aTarget,
                                            nsIDOMEvent* aEvent,
                                            bool* aRetVal) {
  *aRetVal = false;
  nsCOMPtr<EventTarget> target = do_QueryInterface(aTarget);
  RefPtr<Event> event = do_QueryObject(aEvent);
  NS_ENSURE_STATE(target && event);
  return DispatchEventToChromeOnly(target, event, aRetVal);
}

NS_IMETHODIMP
nsDOMWindowUtils::SendContentCommandEvent(const nsAString& aType,
                                          nsITransferable* aTransferable) {
  nsCOMPtr<nsITransferable153> transferable = do_QueryInterface(aTransferable);
  return SendContentCommandEvent(aType, transferable, u""_ns, 0, u""_ns, 0);
}

NS_IMETHODIMP
nsDOMWindowUtils::RemoteFrameFullscreenChanged(nsIDOMElement* aFrameElement) {
  RefPtr<Element> element = ToElement(aFrameElement);
  return RemoteFrameFullscreenChanged(element, false);
}

NS_IMETHODIMP
nsDOMWindowUtils::ExitFullscreen() { return ExitFullscreen(false); }

NS_IMETHODIMP
nsDOMWindowUtils::GetVisitedDependentComputedStyle(
    nsIDOMElement* aElement, const nsAString& aPseudoElement,
    const nsAString& aPropertyName, nsAString& aResult) {
  aResult.Truncate();
  RefPtr<Element> element = ToElement(aElement);
  NS_ENSURE_STATE(element);
  return GetVisitedDependentComputedStyle(element, aPseudoElement,
                                          aPropertyName, aResult);
}

NS_IMETHODIMP
nsDOMWindowUtils::GetOuterWindowID(uint64_t* aWindowID) {
  nsCOMPtr<nsPIDOMWindowOuter> window = do_QueryReferent(mWindow);
  NS_ENSURE_STATE(window);
  *aWindowID = window->WindowID();
  return NS_OK;
}

NS_IMETHODIMP
nsDOMWindowUtils::GetCurrentInnerWindowID(uint64_t* aWindowID) {
  nsCOMPtr<nsPIDOMWindowOuter> window = do_QueryReferent(mWindow);
  NS_ENSURE_TRUE(window, NS_ERROR_NOT_AVAILABLE);
  nsPIDOMWindowInner* inner = window->GetCurrentInnerWindow();
  if (!inner) {
    return NS_ERROR_NOT_AVAILABLE;
  }
  *aWindowID = inner->WindowID();
  return NS_OK;
}

NS_IMETHODIMP
nsDOMWindowUtils::SetDesktopModeViewport(bool aDesktopMode) {
  nsCOMPtr<nsPIDOMWindowOuter> window = do_QueryReferent(mWindow);
  NS_ENSURE_STATE(window);
  RefPtr<BrowsingContext> bc = window->GetBrowsingContext();
  NS_ENSURE_STATE(bc);
  return bc->SetForceDesktopViewport(aDesktopMode);
}

NS_IMETHODIMP
nsDOMWindowUtils::GetSupportsHardwareH264Decoding(
    JS::MutableHandle<JS::Value> aPromise) {
  // The 52 layer-manager probe is gone from 153.
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP
nsDOMWindowUtils::StopFrameTimeRecording(uint32_t aStartIndex,
                                         uint32_t* aFrameCount,
                                         float** aFrameIntervals) {
  NS_ENSURE_ARG_POINTER(aFrameCount);
  NS_ENSURE_ARG_POINTER(aFrameIntervals);

  nsTArray<float> intervals;
  nsresult rv = StopFrameTimeRecording(aStartIndex, intervals);
  NS_ENSURE_SUCCESS(rv, rv);

  *aFrameCount = intervals.Length();
  *aFrameIntervals =
      static_cast<float*>(moz_xmalloc(*aFrameCount * sizeof(float)));
  for (uint32_t i = 0; i < *aFrameCount; i++) {
    (*aFrameIntervals)[i] = intervals[i];
  }
  return NS_OK;
}

NS_IMETHODIMP
nsDOMWindowUtils::BeginTabSwitch() {
  // 153's layer managers have no tab switch telemetry hook.
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP
nsDOMWindowUtils::GetOuterWindowWithId(uint64_t aWindowID,
                                       nsIDOMWindow** aWindow) {
  RefPtr<nsGlobalWindowOuter> outer =
      nsGlobalWindowOuter::GetOuterWindowWithId(aWindowID);
  nsCOMPtr<nsIDOMWindow> window = do_QueryObject(outer);
  window.forget(aWindow);
  return NS_OK;
}

NS_IMETHODIMP
nsDOMWindowUtils::GetContainerElement(nsIDOMElement** aResult) {
  nsCOMPtr<nsPIDOMWindowOuter> window = do_QueryReferent(mWindow);
  NS_ENSURE_STATE(window);
  nsCOMPtr<nsIDOMElement> element =
      do_QueryInterface(window->GetFrameElementInternal());
  element.forget(aResult);
  return NS_OK;
}

NS_IMETHODIMP
nsDOMWindowUtils::RenderDocument(const nsRect& aRect, uint32_t aFlags,
                                 nscolor aBackgroundColor,
                                 gfxContext* aThebesContext) {
  RefPtr<Document> doc = GetDocument();
  NS_ENSURE_TRUE(doc, NS_ERROR_FAILURE);
  RefPtr<PresShell> presShell = doc->GetPresShell();
  NS_ENSURE_TRUE(presShell, NS_ERROR_FAILURE);
  // 52's nsIPresShell::RENDER_* bits are 153's RenderDocumentFlags.
  return presShell->RenderDocument(aRect,
                                   static_cast<RenderDocumentFlags>(aFlags),
                                   aBackgroundColor, aThebesContext);
}

NS_IMETHODIMP
nsDOMWindowUtils::SetAsyncScrollOffset(nsIDOMNode* aNode, float aX,
                                       float aY) {
  RefPtr<Element> element = ToElement(aNode);
  if (!element) {
    return NS_ERROR_INVALID_ARG;
  }
  return SetAsyncScrollOffset(element, aX, aY);
}

NS_IMETHODIMP
nsDOMWindowUtils::SetAsyncZoom(nsIDOMNode* aRootElement, float aValue) {
  RefPtr<Element> element = ToElement(aRootElement);
  if (!element) {
    return NS_ERROR_INVALID_ARG;
  }
  return SetAsyncZoom(element, aValue);
}

NS_IMETHODIMP
nsDOMWindowUtils::FlushApzRepaints(bool* aOutResult) {
  return FlushApzRepaints(nullptr, aOutResult);
}

NS_IMETHODIMP
nsDOMWindowUtils::ComputeAnimationDistance(nsIDOMElement* aElement,
                                           const nsAString& aProperty,
                                           const nsAString& aValue1,
                                           const nsAString& aValue2,
                                           double* aResult) {
  RefPtr<Element> element = ToElement(aElement);
  NS_ENSURE_ARG(element);
  return ComputeAnimationDistance(element, aProperty, aValue1, aValue2,
                                  aResult);
}

NS_IMETHODIMP
nsDOMWindowUtils::WrapDOMFile(nsIFile* aFile, nsISupports** aDOMFile) {
  if (!aFile) {
    return NS_ERROR_FAILURE;
  }
  nsCOMPtr<nsPIDOMWindowOuter> window = do_QueryReferent(mWindow);
  NS_ENSURE_STATE(window);
  nsCOMPtr<nsIGlobalObject> global =
      do_QueryInterface(window->GetCurrentInnerWindow());
  if (!global) {
    return NS_ERROR_FAILURE;
  }
  RefPtr<File> file = File::CreateFromFile(global, aFile);
  NS_ENSURE_STATE(file);
  nsCOMPtr<nsISupports> supports = ToSupports(file);
  supports.forget(aDOMFile);
  return NS_OK;
}

NS_IMETHODIMP
nsDOMWindowUtils::GetFocusedInputType(char** aType) {
  NS_ENSURE_ARG_POINTER(aType);
  nsAutoString type;
  nsresult rv = GetFocusedInputType(type);
  NS_ENSURE_SUCCESS(rv, rv);
  *aType = ToNewCString(NS_ConvertUTF16toUTF8(type));
  return NS_OK;
}

NS_IMETHODIMP
nsDOMWindowUtils::GetViewId(nsIDOMElement* aElement, nsViewID* aResult) {
  RefPtr<Element> element = ToElement(aElement);
  if (!element) {
    return NS_ERROR_NOT_AVAILABLE;
  }
  return GetViewId(element, aResult);
}

NS_IMETHODIMP
nsDOMWindowUtils::LeafLayersPartitionWindow(bool* aResult) {
  // 52 checked the layer tree in debug builds only and answered true
  // otherwise; 153 has no layer tree.
  *aResult = true;
  return NS_OK;
}

NS_IMETHODIMP
nsDOMWindowUtils::CheckAndClearPaintedState(nsIDOMElement* aElement,
                                            bool* aResult) {
  RefPtr<Element> element = ToElement(aElement);
  if (!element) {
    return NS_ERROR_INVALID_ARG;
  }
  return CheckAndClearPaintedState(element, aResult);
}

NS_IMETHODIMP
nsDOMWindowUtils::IsPartOfOpaqueLayer(nsIDOMElement* aElement, bool* aResult) {
  // 153 paints through WebRender and has no painted layers.
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP
nsDOMWindowUtils::NumberOfAssignedPaintedLayers(nsIDOMElement** aElements,
                                                uint32_t aCount,
                                                uint32_t* aResult) {
  // 153 paints through WebRender and has no painted layers.
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP
nsDOMWindowUtils::GetFileReferences(const nsAString& aDatabaseName,
                                    int64_t aId,
                                    JS::Handle<JS::Value> aOptions,
                                    int32_t* aRefCnt, int32_t* aDBRefCnt,
                                    int32_t* aSliceRefCnt, JSContext* aCx,
                                    bool* aResult) {
  // 153 picks the persistence type from the window and no longer counts
  // slice references.
  nsresult rv = GetFileReferences(aDatabaseName, aId, aRefCnt, aDBRefCnt,
                                  aResult);
  NS_ENSURE_SUCCESS(rv, rv);
  *aSliceRefCnt = -1;
  return NS_OK;
}

NS_IMETHODIMP
nsDOMWindowUtils::IsIncrementalGCEnabled(JSContext* aCx, bool* aResult) {
  *aResult = JS::IsIncrementalGCEnabled(aCx);
  return NS_OK;
}

NS_IMETHODIMP
nsDOMWindowUtils::GetPlugins(JSContext* aCx,
                             JS::MutableHandle<JS::Value> aPlugins) {
  // 153 runs no plugins, so a document never has any.
  JS::Rooted<JSObject*> plugins(aCx, JS::NewArrayObject(aCx, 0));
  NS_ENSURE_TRUE(plugins, NS_ERROR_OUT_OF_MEMORY);
  aPlugins.setObject(*plugins);
  return NS_OK;
}

NS_IMETHODIMP
nsDOMWindowUtils::SetScrollPositionClampingScrollPortSize(float aWidth,
                                                          float aHeight) {
  // 153 calls the scroll-position clamping size the visual viewport size.
  return SetVisualViewportSize(aWidth, aHeight);
}

NS_IMETHODIMP
nsDOMWindowUtils::AddSheet(nsIDOMStyleSheet* aSheet, uint32_t aSheetType) {
  NS_ENSURE_ARG_POINTER(aSheet);
  // 153's style sheet service preloads sheets as nsIPreloadedStyleSheet.
  if (nsCOMPtr<nsIPreloadedStyleSheet> preloaded = do_QueryInterface(aSheet)) {
    return AddSheet(preloaded, aSheetType);
  }

  NS_ENSURE_ARG(aSheetType == WU153::AGENT_SHEET ||
                aSheetType == WU153::USER_SHEET ||
                aSheetType == WU153::AUTHOR_SHEET);

  RefPtr<Document> doc = GetDocument();
  NS_ENSURE_TRUE(doc, NS_ERROR_FAILURE);

  // Only StyleSheet answers nsIDOMStyleSheet.
  nsCOMPtr<nsICSSLoaderObserver> observer = do_QueryInterface(aSheet);
  NS_ENSURE_TRUE(observer, NS_ERROR_FAILURE);
  RefPtr<StyleSheet> sheet = static_cast<StyleSheet*>(observer.get());
  if (sheet->GetAssociatedDocument()) {
    return NS_ERROR_INVALID_ARG;
  }

  Document::additionalSheetType type;
  switch (aSheetType) {
    case WU153::AGENT_SHEET:
      type = Document::eAgentSheet;
      break;
    case WU153::USER_SHEET:
      type = Document::eUserSheet;
      break;
    default:
      type = Document::eAuthorSheet;
      break;
  }
  return doc->AddAdditionalStyleSheet(type, sheet);
}

NS_IMETHODIMP
nsDOMWindowUtils::IsNodeDisabledForEvents(nsIDOMNode* aNode, bool* aRetVal) {
  nsCOMPtr<nsINode> node = ToNode(aNode);
  return IsNodeDisabledForEvents(node, aRetVal);
}

NS_IMETHODIMP
nsDOMWindowUtils::GetPaintFlashing(bool* aRetVal) {
  // Paint flashing is a WebRender debug flag in 153, not per pres context.
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP
nsDOMWindowUtils::SetPaintFlashing(bool aPaintFlashing) {
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP
nsDOMWindowUtils::GetOMTAStyle(nsIDOMElement* aElement,
                               const nsAString& aProperty,
                               const nsAString& aPseudoElement,
                               nsAString& aResult) {
  RefPtr<Element> element = ToElement(aElement);
  if (!element) {
    return NS_ERROR_INVALID_ARG;
  }
  return GetOMTAStyle(element, aProperty, aPseudoElement, aResult);
}

NS_IMETHODIMP
nsDOMWindowUtils::RequestCompositorProperty(const nsAString& aProperty,
                                            float* aResult) {
  // 153's compositor answers no property requests.
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP
nsDOMWindowUtils::GetContentAPZTestData(
    JSContext* aContext, JS::MutableHandle<JS::Value> aOutContentTestData) {
  return GetContentAPZTestData(nullptr, aContext, aOutContentTestData);
}

NS_IMETHODIMP
nsDOMWindowUtils::GetCompositorAPZTestData(
    JSContext* aContext, JS::MutableHandle<JS::Value> aOutCompositorTestData) {
  return GetCompositorAPZTestData(nullptr, aContext, aOutCompositorTestData);
}

NS_IMETHODIMP
nsDOMWindowUtils::PostRestyleSelfEvent(nsIDOMElement* aElement) {
  RefPtr<Element> element = ToElement(aElement);
  if (!element) {
    return NS_ERROR_INVALID_ARG;
  }
  return PostRestyleSelfEvent(element);
}

NS_IMETHODIMP
nsDOMWindowUtils::GetMediaSuspend(uint32_t* aSuspend) {
  // 153 suspends media per browsing context through the media controller.
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP
nsDOMWindowUtils::SetMediaSuspend(uint32_t aSuspend) {
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP
nsDOMWindowUtils::GetAudioMuted(bool* aMuted) {
  nsCOMPtr<nsPIDOMWindowOuter> window = do_QueryReferent(mWindow);
  NS_ENSURE_STATE(window);
  *aMuted = window->GetAudioMuted();
  return NS_OK;
}

NS_IMETHODIMP
nsDOMWindowUtils::SetAudioMuted(bool aMuted) {
  // 153 mutes per top-level browsing context, from the parent process.
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP
nsDOMWindowUtils::GetAudioVolume(float* aVolume) {
  // 153 has no per-window audio volume.
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP
nsDOMWindowUtils::SetAudioVolume(float aVolume) {
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP
nsDOMWindowUtils::XpconnectArgument(nsIDOMWindowUtils* aThis) {
  // Do nothing.
  return NS_OK;
}

NS_IMETHODIMP
nsDOMWindowUtils::GetElementsRestyled(uint64_t* aResult) {
  // 153's style system no longer counts restyled elements.
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP
nsDOMWindowUtils::SetChromeMargin(int32_t aTop, int32_t aRight,
                                  int32_t aBottom, int32_t aLeft) {
  // 153 replaced non-client margins with setCustomTitlebar/setResizeMargin.
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP
nsDOMWindowUtils::GetServiceWorkersTestingEnabled(bool* aEnabled) {
  nsCOMPtr<nsPIDOMWindowOuter> window = do_QueryReferent(mWindow);
  NS_ENSURE_STATE(window);
  RefPtr<BrowsingContext> bc = window->GetBrowsingContext();
  NS_ENSURE_STATE(bc);
  *aEnabled = bc->Top()->ServiceWorkersTestingEnabled();
  return NS_OK;
}

NS_IMETHODIMP
nsDOMWindowUtils::SetServiceWorkersTestingEnabled(bool aEnabled) {
  nsCOMPtr<nsPIDOMWindowOuter> window = do_QueryReferent(mWindow);
  NS_ENSURE_STATE(window);
  RefPtr<BrowsingContext> bc = window->GetBrowsingContext();
  NS_ENSURE_STATE(bc);
  return bc->Top()->SetServiceWorkersTestingEnabled(aEnabled);
}

NS_IMETHODIMP
nsDOMWindowUtils::ForceUseCounterFlush(nsIDOMNode* aNode) {
  NS_ENSURE_ARG_POINTER(aNode);
  nsCOMPtr<nsINode> node = ToNode(aNode);
  if (Document* doc = Document::FromNodeOrNull(node)) {
    doc->ReportDocumentUseCounters();
  }
  return NS_OK;
}

NS_IMETHODIMP
nsDOMWindowUtils::SetNextPaintSyncId(int32_t aSyncId) {
  // 153 has no client layer manager to carry a paint sync id.
  return NS_ERROR_NOT_IMPLEMENTED;
}
