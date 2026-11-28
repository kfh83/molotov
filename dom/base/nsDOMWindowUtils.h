/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef nsDOMWindowUtils_h_
#define nsDOMWindowUtils_h_

#include "mozilla/BasicEvents.h"
#include "mozilla/Result.h"
#include "nsIDOMWindowUtils.h"
#include "nsIDOMWindowUtils153.h"
#include "nsTArray.h"
#include "nsWeakReference.h"

class nsGlobalWindowOuter;
class nsINode;
class nsIDocShell153;
class nsIWidget;
class nsPresContext;
struct nsPoint;

namespace mozilla {
class PresShell;
namespace dom {
class Document;
class Element;
}  // namespace dom
namespace layers {
class LayerTransactionChild;
class WebRenderBridgeChild;
}  // namespace layers
}  // namespace mozilla

class nsTranslationNodeList final : public nsITranslationNodeList {
 public:
  nsTranslationNodeList() {
    mNodes.SetCapacity(1000);
    mNodeIsRoot.SetCapacity(1000);
  }

  NS_DECL_ISUPPORTS
  NS_DECL_NSITRANSLATIONNODELIST

  void AppendElement(nsINode* aElement, bool aIsRoot) {
    mNodes.AppendElement(aElement);
    mNodeIsRoot.AppendElement(aIsRoot);
  }

 private:
  ~nsTranslationNodeList();

  nsTArray<nsCOMPtr<nsINode>> mNodes;
  nsTArray<bool> mNodeIsRoot;
};

class nsDOMWindowUtils final : public nsIDOMWindowUtils,
                               public nsIDOMWindowUtils153,
                               public nsSupportsWeakReference {
  using TextEventDispatcher = mozilla::widget::TextEventDispatcher;

 public:
  explicit nsDOMWindowUtils(nsGlobalWindowOuter* aWindow);
  NS_DECL_ISUPPORTS
  NS_DECL_NSIDOMWINDOWUTILS153

  // Constants both twins declare (with the same values).
  using nsIDOMWindowUtils153::MODIFIER_ALT;
  using nsIDOMWindowUtils153::MODIFIER_CONTROL;
  using nsIDOMWindowUtils153::MODIFIER_SHIFT;
  using nsIDOMWindowUtils153::MODIFIER_META;
  using nsIDOMWindowUtils153::MODIFIER_ALTGRAPH;
  using nsIDOMWindowUtils153::MODIFIER_CAPSLOCK;
  using nsIDOMWindowUtils153::MODIFIER_FN;
  using nsIDOMWindowUtils153::MODIFIER_FNLOCK;
  using nsIDOMWindowUtils153::MODIFIER_NUMLOCK;
  using nsIDOMWindowUtils153::MODIFIER_SCROLLLOCK;
  using nsIDOMWindowUtils153::MODIFIER_SYMBOL;
  using nsIDOMWindowUtils153::MODIFIER_SYMBOLLOCK;
  using nsIDOMWindowUtils153::WHEEL_EVENT_CAUSED_BY_NO_LINE_OR_PAGE_DELTA_DEVICE;
  using nsIDOMWindowUtils153::WHEEL_EVENT_CAUSED_BY_MOMENTUM;
  using nsIDOMWindowUtils153::WHEEL_EVENT_CUSTOMIZED_BY_USER_PREFS;
  using nsIDOMWindowUtils153::WHEEL_EVENT_EXPECTED_OVERFLOW_DELTA_X_ZERO;
  using nsIDOMWindowUtils153::WHEEL_EVENT_EXPECTED_OVERFLOW_DELTA_X_POSITIVE;
  using nsIDOMWindowUtils153::WHEEL_EVENT_EXPECTED_OVERFLOW_DELTA_X_NEGATIVE;
  using nsIDOMWindowUtils153::WHEEL_EVENT_EXPECTED_OVERFLOW_DELTA_Y_ZERO;
  using nsIDOMWindowUtils153::WHEEL_EVENT_EXPECTED_OVERFLOW_DELTA_Y_POSITIVE;
  using nsIDOMWindowUtils153::WHEEL_EVENT_EXPECTED_OVERFLOW_DELTA_Y_NEGATIVE;
  using nsIDOMWindowUtils153::MOUSESCROLL_PREFER_WIDGET_AT_POINT;
  using nsIDOMWindowUtils153::MOUSESCROLL_SCROLL_LINES;
  using nsIDOMWindowUtils153::MOUSESCROLL_WIN_SCROLL_LPARAM_NOT_NULL;
  using nsIDOMWindowUtils153::TOUCH_HOVER;
  using nsIDOMWindowUtils153::TOUCH_CONTACT;
  using nsIDOMWindowUtils153::TOUCH_REMOVE;
  using nsIDOMWindowUtils153::TOUCH_CANCEL;
  using nsIDOMWindowUtils153::IME_STATUS_DISABLED;
  using nsIDOMWindowUtils153::IME_STATUS_ENABLED;
  using nsIDOMWindowUtils153::IME_STATUS_PASSWORD;
  using nsIDOMWindowUtils153::QUERY_CONTENT_FLAG_SELECTION_SPELLCHECK;
  using nsIDOMWindowUtils153::QUERY_CONTENT_FLAG_SELECTION_IME_RAWINPUT;
  using nsIDOMWindowUtils153::QUERY_CONTENT_FLAG_SELECTION_IME_SELECTEDRAWTEXT;
  using nsIDOMWindowUtils153::QUERY_CONTENT_FLAG_SELECTION_IME_CONVERTEDTEXT;
  using nsIDOMWindowUtils153::
      QUERY_CONTENT_FLAG_SELECTION_IME_SELECTEDCONVERTEDTEXT;
  using nsIDOMWindowUtils153::QUERY_CONTENT_FLAG_SELECTION_ACCESSIBILITY;
  using nsIDOMWindowUtils153::QUERY_CONTENT_FLAG_SELECTION_FIND;
  using nsIDOMWindowUtils153::QUERY_CONTENT_FLAG_SELECTION_URLSECONDARY;
  using nsIDOMWindowUtils153::QUERY_CONTENT_FLAG_SELECTION_URLSTRIKEOUT;
  using nsIDOMWindowUtils153::
      QUERY_CONTENT_FLAG_OFFSET_RELATIVE_TO_INSERTION_POINT;
  using nsIDOMWindowUtils153::QUERY_SELECTED_TEXT;
  using nsIDOMWindowUtils153::QUERY_TEXT_CONTENT;
  using nsIDOMWindowUtils153::QUERY_CARET_RECT;
  using nsIDOMWindowUtils153::QUERY_TEXT_RECT;
  using nsIDOMWindowUtils153::QUERY_EDITOR_RECT;
  using nsIDOMWindowUtils153::QUERY_CHARACTER_AT_POINT;
  using nsIDOMWindowUtils153::QUERY_TEXT_RECT_ARRAY;
  using nsIDOMWindowUtils153::SELECTION_SET_FLAG_USE_NATIVE_LINE_BREAK;
  using nsIDOMWindowUtils153::SELECTION_SET_FLAG_USE_XP_LINE_BREAK;
  using nsIDOMWindowUtils153::SELECTION_SET_FLAG_REVERSE;
  using nsIDOMWindowUtils153::SELECT_CHARACTER;
  using nsIDOMWindowUtils153::SELECT_CLUSTER;
  using nsIDOMWindowUtils153::SELECT_WORD;
  using nsIDOMWindowUtils153::SELECT_LINE;
  using nsIDOMWindowUtils153::SELECT_BEGINLINE;
  using nsIDOMWindowUtils153::SELECT_ENDLINE;
  using nsIDOMWindowUtils153::SELECT_PARAGRAPH;
  using nsIDOMWindowUtils153::SELECT_WORDNOSPACE;
  using nsIDOMWindowUtils153::AGENT_SHEET;
  using nsIDOMWindowUtils153::USER_SHEET;
  using nsIDOMWindowUtils153::AUTHOR_SHEET;
  using nsIDOMWindowUtils153::MOUSE_BUTTONS_NO_BUTTON;
  using nsIDOMWindowUtils153::MOUSE_BUTTONS_LEFT_BUTTON;
  using nsIDOMWindowUtils153::MOUSE_BUTTONS_RIGHT_BUTTON;
  using nsIDOMWindowUtils153::MOUSE_BUTTONS_MIDDLE_BUTTON;
  using nsIDOMWindowUtils153::MOUSE_BUTTONS_4TH_BUTTON;
  using nsIDOMWindowUtils153::MOUSE_BUTTONS_5TH_BUTTON;

  // Firefox 52's nsIDOMWindowUtils members that nsIDOMWindowUtils153 lacks or
  // declares with another signature (nsDOMWindowUtils52.cpp); the members both
  // twins share are declared above.
  NS_IMETHOD GetCursorType(int16_t* _retval) override;
  NS_IMETHOD Redraw(uint32_t aCount, uint32_t* _retval) override;
  NS_IMETHOD GetContentViewerSize(uint32_t* aDisplayWidth,
                                  uint32_t* aDisplayHeight) override;
  NS_IMETHOD SetDisplayPortForElement(float aXPx, float aYPx, float aWidthPx,
                                      float aHeightPx, nsIDOMElement* aElement,
                                      uint32_t aPriority) override;
  NS_IMETHOD SetDisplayPortMarginsForElement(float aLeftMargin,
                                             float aTopMargin,
                                             float aRightMargin,
                                             float aBottomMargin,
                                             nsIDOMElement* aElement,
                                             uint32_t aPriority) override;
  NS_IMETHOD SetDisplayPortBaseForElement(int32_t aX, int32_t aY,
                                          int32_t aWidth, int32_t aHeight,
                                          nsIDOMElement* aElement) override;
  NS_IMETHOD SetResolution(float aResolution) override;
  NS_IMETHOD GetIsResolutionSet(bool* aIsResolutionSet) override;
  MOZ_CAN_RUN_SCRIPT_BOUNDARY NS_IMETHOD SendMouseEvent(
      const nsAString& aType, float aX, float aY, int32_t aButton,
      int32_t aClickCount, int32_t aModifiers, bool aIgnoreRootScrollFrame,
      float aPressure, uint16_t aInputSourceArg, bool aIsDOMEventSynthesized,
      bool aIsWidgetEventSynthesized, int32_t aButtons, uint8_t _argc,
      bool* _retval) override;
  MOZ_CAN_RUN_SCRIPT_BOUNDARY NS_IMETHOD SendPointerEvent(
      const nsAString& aType, float aX, float aY, int32_t aButton,
      int32_t aClickCount, int32_t aModifiers, bool aIgnoreRootScrollFrame,
      float aPressure, uint16_t aInputSourceArg, int32_t aPointerId,
      int32_t aWidth, int32_t aHeight, int32_t aTiltX, int32_t aTiltY,
      bool aIsPrimary, bool aIsSynthesized, uint8_t _argc,
      bool* _retval) override;
  MOZ_CAN_RUN_SCRIPT_BOUNDARY NS_IMETHOD SendTouchEvent(
      const nsAString& aType, uint32_t* aIdentifiers, int32_t* aXs,
      int32_t* aYs, uint32_t* aRxs, uint32_t* aRys, float* aRotationAngles,
      float* aForces, uint32_t count, int32_t aModifiers,
      bool aIgnoreRootScrollFrame, bool* _retval) override;
  MOZ_CAN_RUN_SCRIPT_BOUNDARY NS_IMETHOD SendMouseEventToWindow(
      const nsAString& aType, float aX, float aY, int32_t aButton,
      int32_t aClickCount, int32_t aModifiers, bool aIgnoreRootScrollFrame,
      float aPressure, uint16_t aInputSourceArg, bool aIsDOMEventSynthesized,
      bool aIsWidgetEventSynthesized, int32_t aButtons,
      uint8_t _argc) override;
  MOZ_CAN_RUN_SCRIPT_BOUNDARY NS_IMETHOD SendPointerEventToWindow(
      const nsAString& aType, float aX, float aY, int32_t aButton,
      int32_t aClickCount, int32_t aModifiers, bool aIgnoreRootScrollFrame,
      float aPressure, uint16_t aInputSourceArg, int32_t aPointerId,
      int32_t aWidth, int32_t aHeight, int32_t aTiltX, int32_t aTiltY,
      bool aIsPrimary, bool aIsSynthesized, uint8_t _argc) override;
  MOZ_CAN_RUN_SCRIPT_BOUNDARY NS_IMETHOD SendTouchEventToWindow(
      const nsAString& aType, uint32_t* aIdentifiers, int32_t* aXs,
      int32_t* aYs, uint32_t* aRxs, uint32_t* aRys, float* aRotationAngles,
      float* aForces, uint32_t count, int32_t aModifiers,
      bool aIgnoreRootScrollFrame, bool* _retval) override;
  NS_IMETHOD SendWheelEvent(float aX, float aY, double aDeltaX,
                            double aDeltaY, double aDeltaZ,
                            uint32_t aDeltaMode, int32_t aModifiers,
                            int32_t aLineOrPageDeltaX,
                            int32_t aLineOrPageDeltaY,
                            uint32_t aOptions) override;
  MOZ_CAN_RUN_SCRIPT_BOUNDARY NS_IMETHOD SendKeyEvent(
      const nsAString& aType, int32_t aKeyCode, int32_t aCharCode,
      int32_t aModifiers, uint32_t aAdditionalFlags, bool* _retval) override;
  NS_IMETHOD SendNativeKeyEvent(int32_t aNativeKeyboardLayout,
                                int32_t aNativeKeyCode, int32_t aModifierFlags,
                                const nsAString& aCharacters,
                                const nsAString& aUnmodifiedCharacters,
                                nsIObserver* aObserver) override;
  NS_IMETHOD SendNativeMouseEvent(int32_t aScreenX, int32_t aScreenY,
                                  int32_t aNativeMessage,
                                  int32_t aModifierFlags,
                                  nsIDOMElement* aElement,
                                  nsIObserver* aObserver) override;
  NS_IMETHOD SendNativeMouseMove(int32_t aScreenX, int32_t aScreenY,
                                 nsIDOMElement* aElement,
                                 nsIObserver* aObserver) override;
  NS_IMETHOD SendNativeMouseScrollEvent(
      int32_t aScreenX, int32_t aScreenY, uint32_t aNativeMessage,
      double aDeltaX, double aDeltaY, double aDeltaZ, uint32_t aModifierFlags,
      uint32_t aAdditionalFlags, nsIDOMElement* aElement,
      nsIObserver* aObserver) override;
  NS_IMETHOD SendNativeTouchPoint(uint32_t aPointerId, uint32_t aTouchState,
                                  int32_t aScreenX, int32_t aScreenY,
                                  double aPressure, uint32_t aOrientation,
                                  nsIObserver* aObserver) override;
  NS_IMETHOD SendNativeTouchTap(int32_t aScreenX, int32_t aScreenY,
                                bool aLongTap,
                                nsIObserver* aObserver) override;
  NS_IMETHOD ClearNativeTouchSequence(nsIObserver* aObserver) override;
  MOZ_CAN_RUN_SCRIPT_BOUNDARY NS_IMETHOD Focus(
      nsIDOMElement* aElement) override;
  NS_IMETHOD GarbageCollect(nsICycleCollectorListener* aListener,
                            int32_t aExtraForgetSkippableCalls) override;
  NS_IMETHOD CycleCollect(nsICycleCollectorListener* aListener,
                          int32_t aExtraForgetSkippableCalls) override;
  NS_IMETHOD RunNextCollectorTimer() override;
  NS_IMETHOD ElementFromPoint(float aX, float aY, bool aIgnoreRootScrollFrame,
                              bool aFlushLayout,
                              nsIDOMElement** _retval) override;
  NS_IMETHOD NodesFromRect(float aX, float aY, float aTopSize,
                           float aRightSize, float aBottomSize,
                           float aLeftSize, bool aIgnoreRootScrollFrame,
                           bool aFlushLayout,
                           nsIDOMNodeList** _retval) override;
  NS_IMETHOD GetTranslationNodes(nsIDOMNode* aRoot,
                                 nsITranslationNodeList** _retval) override;
  NS_IMETHOD CompareCanvases(nsIDOMHTMLCanvasElement* aCanvas1,
                             nsIDOMHTMLCanvasElement* aCanvas2,
                             uint32_t* aMaxDifference,
                             uint32_t* _retval) override;
  NS_IMETHOD ClearMozAfterPaintEvents() override;
  NS_IMETHOD GetBoundsWithoutFlushing(nsIDOMElement* aElement,
                                      nsIDOMClientRect** _retval) override;
  NS_IMETHOD GetRootBounds(nsIDOMClientRect** _retval) override;
  NS_IMETHOD GetScreenPixelsPerCSSPixel(
      float* aScreenPixelsPerCSSPixel) override;
  NS_IMETHOD GetFullZoom(float* aFullZoom) override;
  MOZ_CAN_RUN_SCRIPT_BOUNDARY NS_IMETHOD DispatchDOMEventViaPresShell(
      nsIDOMNode* aTarget, nsIDOMEvent* aEvent, bool aTrusted,
      bool* _retval) override;
  MOZ_CAN_RUN_SCRIPT_BOUNDARY NS_IMETHOD DispatchEventToChromeOnly(
      nsIDOMEventTarget* aTarget, nsIDOMEvent* aEvent,
      bool* _retval) override;
  NS_IMETHOD SendContentCommandEvent(const nsAString& aType,
                                     nsITransferable* aTransferable) override;
  NS_IMETHOD RemoteFrameFullscreenChanged(
      nsIDOMElement* aFrameElement) override;
  NS_IMETHOD ExitFullscreen() override;
  NS_IMETHOD GetVisitedDependentComputedStyle(nsIDOMElement* aElement,
                                              const nsAString& aPseudoElement,
                                              const nsAString& aPropertyName,
                                              nsAString& _retval) override;
  NS_IMETHOD GetOuterWindowID(uint64_t* aOuterWindowID) override;
  NS_IMETHOD GetCurrentInnerWindowID(uint64_t* aCurrentInnerWindowID) override;
  NS_IMETHOD SetDesktopModeViewport(bool aDesktopModeViewport) override;
  NS_IMETHOD GetSupportsHardwareH264Decoding(
      JS::MutableHandle<JS::Value> aSupportsHardwareH264Decoding) override;
  NS_IMETHOD StopFrameTimeRecording(uint32_t startIndex, uint32_t* frameCount,
                                    float** frameIntervals) override;
  NS_IMETHOD BeginTabSwitch() override;
  NS_IMETHOD GetOuterWindowWithId(uint64_t aOuterWindowID,
                                  nsIDOMWindow** _retval) override;
  NS_IMETHOD GetContainerElement(nsIDOMElement** aContainerElement) override;
  NS_IMETHOD RenderDocument(const nsRect& aRect, uint32_t aFlags,
                            nscolor aBackgroundColor,
                            gfxContext* aThebesContext) override;
  NS_IMETHOD SetAsyncScrollOffset(nsIDOMNode* aNode, float aX,
                                  float aY) override;
  NS_IMETHOD SetAsyncZoom(nsIDOMNode* aRootElement, float aValue) override;
  NS_IMETHOD FlushApzRepaints(bool* _retval) override;
  NS_IMETHOD ComputeAnimationDistance(nsIDOMElement* element,
                                      const nsAString& property,
                                      const nsAString& value1,
                                      const nsAString& value2,
                                      double* _retval) override;
  NS_IMETHOD WrapDOMFile(nsIFile* aFile, nsISupports** _retval) override;
  NS_IMETHOD GetFocusedInputType(char** aFocusedInputType) override;
  NS_IMETHOD GetViewId(nsIDOMElement* aElement, nsViewID* _retval) override;
  NS_IMETHOD LeafLayersPartitionWindow(bool* _retval) override;
  NS_IMETHOD CheckAndClearPaintedState(nsIDOMElement* aElement,
                                       bool* _retval) override;
  NS_IMETHOD IsPartOfOpaqueLayer(nsIDOMElement* aElement,
                                 bool* _retval) override;
  NS_IMETHOD NumberOfAssignedPaintedLayers(nsIDOMElement** aElements,
                                           uint32_t count,
                                           uint32_t* _retval) override;
  NS_IMETHOD GetFileReferences(const nsAString& aDatabaseName, int64_t aId,
                               JS::Handle<JS::Value> aOptions,
                               int32_t* aRefCnt, int32_t* aDBRefCnt,
                               int32_t* aSliceRefCnt, JSContext* cx,
                               bool* _retval) override;
  NS_IMETHOD IsIncrementalGCEnabled(JSContext* cx, bool* _retval) override;
  NS_IMETHOD GetPlugins(JSContext* cx,
                        JS::MutableHandle<JS::Value> aPlugins) override;
  NS_IMETHOD SetScrollPositionClampingScrollPortSize(float aWidth,
                                                     float aHeight) override;
  NS_IMETHOD AddSheet(nsIDOMStyleSheet* sheet, uint32_t type) override;
  NS_IMETHOD IsNodeDisabledForEvents(nsIDOMNode* aNode,
                                     bool* _retval) override;
  NS_IMETHOD GetPaintFlashing(bool* aPaintFlashing) override;
  NS_IMETHOD SetPaintFlashing(bool aPaintFlashing) override;
  NS_IMETHOD GetOMTAStyle(nsIDOMElement* aElement, const nsAString& aProperty,
                          const nsAString& aPseudoElement,
                          nsAString& _retval) override;
  NS_IMETHOD RequestCompositorProperty(const nsAString& aProperty,
                                       float* _retval) override;
  NS_IMETHOD GetContentAPZTestData(JSContext* cx,
                                   JS::MutableHandle<JS::Value> _retval) override;
  NS_IMETHOD GetCompositorAPZTestData(
      JSContext* cx, JS::MutableHandle<JS::Value> _retval) override;
  NS_IMETHOD PostRestyleSelfEvent(nsIDOMElement* aElement) override;
  NS_IMETHOD GetMediaSuspend(uint32_t* aMediaSuspend) override;
  NS_IMETHOD SetMediaSuspend(uint32_t aMediaSuspend) override;
  NS_IMETHOD GetAudioMuted(bool* aAudioMuted) override;
  NS_IMETHOD SetAudioMuted(bool aAudioMuted) override;
  NS_IMETHOD GetAudioVolume(float* aAudioVolume) override;
  NS_IMETHOD SetAudioVolume(float aAudioVolume) override;
  NS_IMETHOD XpconnectArgument(nsIDOMWindowUtils* aThis) override;
  NS_IMETHOD GetElementsRestyled(uint64_t* aElementsRestyled) override;
  NS_IMETHOD SetChromeMargin(int32_t aTop, int32_t aRight, int32_t aBottom,
                             int32_t aLeft) override;
  NS_IMETHOD GetServiceWorkersTestingEnabled(
      bool* aServiceWorkersTestingEnabled) override;
  NS_IMETHOD SetServiceWorkersTestingEnabled(
      bool aServiceWorkersTestingEnabled) override;
  NS_IMETHOD ForceUseCounterFlush(nsIDOMNode* aNode) override;
  NS_IMETHOD SetNextPaintSyncId(int32_t aSyncId) override;

 protected:
  ~nsDOMWindowUtils();

  nsWeakPtr mWindow;

  // If aOffset is non-null, it gets filled in with the offset of the root
  // frame of our window to the nearest widget in the app units of our window.
  // Add this offset to any event offset we're given to make it relative to the
  // widget returned by GetWidget.
  nsIWidget* GetWidget(nsPoint* aOffset = nullptr);
  nsIWidget* GetWidgetForElement(mozilla::dom::Element* aElement,
                                 nsPoint* aOffset = nullptr);

  nsIDocShell153* GetDocShell();
  mozilla::PresShell* GetPresShell();
  nsPresContext* GetPresContext();
  mozilla::dom::Document* GetDocument();
  mozilla::layers::WebRenderBridgeChild* GetWebRenderBridge();
  mozilla::layers::CompositorBridgeChild* GetCompositorBridge();

  void ReportErrorMessageForWindow(const nsAString& aErrorMessage,
                                   const char* aClassification,
                                   bool aFromChrome);

 private:
  enum class CoordsType {
    Screen,
    TopLevelWidget,
  };
  mozilla::Result<mozilla::LayoutDeviceRect, nsresult> ConvertTo(
      float aX, float aY, float aWidth, float aHeight, CoordsType);
};

#endif
