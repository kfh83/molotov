/* -*- Mode: C++; tab-width: 2; indent-tabs-mode: nil; c-basic-offset: 2 -*- */
/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

// The 52 nsIHTMLEditor, nsITableEditor, nsIEditorMailSupport,
// nsIHTMLAbsPosEditor, nsIHTMLInlineTableEditor and nsIHTMLObjectResizer
// members, adapted to the 153 implementation.

#include "HTMLEditor.h"

#include "EditAction.h"
#include "EditorDOMPoint.h"
#include "HTMLEditUtils.h"
#include "mozilla/dom/Document.h"
#include "mozilla/dom/Element.h"
#include "mozilla/dom/Event.h"
#include "mozilla/dom/MouseEvent.h"
#include "mozilla/dom/Selection.h"
#include "nsAtom.h"
#include "nsIClipboard.h"
#include "nsIDOMElement.h"
#include "nsIDOMEvent.h"
#include "nsIDOMNode.h"
#include "nsIDOMRange.h"
#include "nsRange.h"
#include "nsQueryObject.h"
#include "nsStyledElement.h"

namespace mozilla {

using namespace dom;

static already_AddRefed<nsINode> NodeFromDOM52(nsISupports* aNode) {
  nsCOMPtr<nsINode> node = do_QueryInterface(aNode);
  return node.forget();
}

static already_AddRefed<Element> ElementFromDOM52(nsISupports* aElement) {
  nsCOMPtr<nsINode> node = do_QueryInterface(aElement);
  RefPtr<Element> element = Element::FromNodeOrNull(node);
  return element.forget();
}

template <typename T52>
static nsresult NodeToDOM52(nsINode* aNode, T52** aResult) {
  *aResult = nullptr;
  if (!aNode) {
    return NS_OK;
  }
  return CallQueryInterface(aNode, aResult);
}

/*****************************************************************************
 * nsIHTMLEditor (52)
 *****************************************************************************/

NS_IMETHODIMP HTMLEditor::AddDefaultProperty(nsIAtom* aProperty,
                                             const nsAString& aAttribute,
                                             const nsAString& aValue) {
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP HTMLEditor::RemoveDefaultProperty(nsIAtom* aProperty,
                                                const nsAString& aAttribute,
                                                const nsAString& aValue) {
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP HTMLEditor::RemoveAllDefaultProperties() { return NS_OK; }

NS_IMETHODIMP HTMLEditor::SetInlineProperty(nsIAtom* aProperty,
                                            const nsAString& aAttribute,
                                            const nsAString& aValue) {
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP HTMLEditor::GetInlineProperty(nsIAtom* aProperty,
                                            const nsAString& aAttribute,
                                            const nsAString& aValue,
                                            bool* aFirst, bool* aAny,
                                            bool* aAll) {
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP HTMLEditor::GetInlinePropertyWithAttrValue(
    nsIAtom* aProperty, const nsAString& aAttribute, const nsAString& aValue,
    bool* aFirst, bool* aAny, bool* aAll, nsAString& aResult) {
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP HTMLEditor::RemoveAllInlineProperties() {
  nsresult rv = RemoveAllInlinePropertiesAsAction();
  return EditorBase::ToGenericNSResult(rv);
}

NS_IMETHODIMP HTMLEditor::RemoveInlineProperty(nsIAtom* aProperty,
                                               const nsAString& aAttribute) {
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP HTMLEditor::IncreaseFontSize() {
  nsresult rv = IncreaseFontSizeAsAction();
  return EditorBase::ToGenericNSResult(rv);
}

NS_IMETHODIMP HTMLEditor::DecreaseFontSize() {
  nsresult rv = DecreaseFontSizeAsAction();
  return EditorBase::ToGenericNSResult(rv);
}

NS_IMETHODIMP HTMLEditor::NodeIsBlock(nsIDOMNode* aNode, bool* aIsBlock) {
  nsCOMPtr<nsINode> node = NodeFromDOM52(aNode);
  return NodeIsBlock(node, aIsBlock);
}

NS_IMETHODIMP HTMLEditor::PasteNoFormatting(int32_t aSelectionType) {
  nsresult rv = PasteNoFormattingAsAction(
      static_cast<nsIClipboard153::ClipboardType>(aSelectionType),
      DispatchPasteEvent::Yes);
  return EditorBase::ToGenericNSResult(rv);
}

NS_IMETHODIMP HTMLEditor::RebuildDocumentFromSource(
    const nsAString& aSourceString) {
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP HTMLEditor::InsertHTMLWithContext(
    const nsAString& aInputString, const nsAString& aContextStr,
    const nsAString& aInfoStr, const nsAString& aFlavor,
    nsIDOMDocument* aSourceDoc, nsIDOMNode* aDestinationNode,
    int32_t aDestinationOffset, bool aDeleteSelection) {
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP HTMLEditor::InsertElementAtSelection(nsIDOMElement* aElement,
                                                   bool aDeleteSelection) {
  RefPtr<Element> element = ElementFromDOM52(aElement);
  return InsertElementAtSelection(element, aDeleteSelection);
}

NS_IMETHODIMP HTMLEditor::SetDocumentTitle(const nsAString& aTitle) {
  RefPtr<Document> document = GetDocument();
  if (NS_WARN_IF(!document)) {
    return NS_ERROR_NOT_INITIALIZED;
  }
  ErrorResult error;
  document->SetTitle(aTitle, error);
  return error.StealNSResult();
}

NS_IMETHODIMP HTMLEditor::SelectElement(nsIDOMElement* aElement) {
  RefPtr<Element> element = ElementFromDOM52(aElement);
  return SelectElement(element);
}

NS_IMETHODIMP HTMLEditor::SetCaretAfterElement(nsIDOMElement* aElement) {
  RefPtr<Element> element = ElementFromDOM52(aElement);
  if (NS_WARN_IF(!element) || NS_WARN_IF(!element->GetParentNode())) {
    return NS_ERROR_INVALID_ARG;
  }
  AutoEditActionDataSetter editActionData(*this, EditAction::eNotEditing);
  if (NS_WARN_IF(!editActionData.CanHandle())) {
    return NS_ERROR_NOT_INITIALIZED;
  }
  return CollapseSelectionTo(EditorRawDOMPoint::After(*element));
}

NS_IMETHODIMP HTMLEditor::SetParagraphFormat(
    const nsAString& aParagraphFormat) {
  nsresult rv = SetParagraphStateAsAction(aParagraphFormat);
  return EditorBase::ToGenericNSResult(rv);
}

NS_IMETHODIMP HTMLEditor::GetIndentState(bool* aCanIndent,
                                         bool* aCanOutdent) {
  if (NS_WARN_IF(!aCanIndent) || NS_WARN_IF(!aCanOutdent)) {
    return NS_ERROR_INVALID_ARG;
  }
  AutoEditActionDataSetter editActionData(*this, EditAction::eNotEditing);
  if (NS_WARN_IF(!editActionData.CanHandle())) {
    return NS_ERROR_NOT_INITIALIZED;
  }
  *aCanIndent = *aCanOutdent =
      IsModifiable() && IsSelectionEditable() && IsStyleEditable();
  return NS_OK;
}

NS_IMETHODIMP HTMLEditor::Indent(const nsAString& aIndent) {
  nsresult rv = aIndent.LowerCaseEqualsLiteral("outdent") ? OutdentAsAction()
                                                          : IndentAsAction();
  return EditorBase::ToGenericNSResult(rv);
}

NS_IMETHODIMP HTMLEditor::Align(const nsAString& aAlign) {
  nsresult rv = AlignAsAction(aAlign);
  return EditorBase::ToGenericNSResult(rv);
}

NS_IMETHODIMP HTMLEditor::GetElementOrParentByTagName(
    const nsAString& aTagName, nsIDOMNode* aNode, nsIDOMElement** aReturn) {
  NS_ENSURE_ARG_POINTER(aReturn);
  *aReturn = nullptr;
  nsCOMPtr<nsINode> node = NodeFromDOM52(aNode);
  RefPtr<Element> element;
  nsresult rv =
      GetElementOrParentByTagName(aTagName, node, getter_AddRefs(element));
  if (NS_FAILED(rv)) {
    return rv;
  }
  nsresult rvQI = NodeToDOM52(element, aReturn);
  return NS_FAILED(rvQI) ? rvQI : rv;
}

NS_IMETHODIMP HTMLEditor::GetSelectedElement(const nsAString& aTagName,
                                             nsIDOMElement** aReturn) {
  NS_ENSURE_ARG_POINTER(aReturn);
  *aReturn = nullptr;
  nsCOMPtr<nsISupports> selected;
  nsresult rv = GetSelectedElement(aTagName, getter_AddRefs(selected));
  if (NS_FAILED(rv)) {
    return rv;
  }
  nsCOMPtr<nsINode> node = do_QueryInterface(selected);
  return NodeToDOM52(node, aReturn);
}

NS_IMETHODIMP HTMLEditor::GetHeadContentsAsHTML(nsAString& aOutput) {
  aOutput.Truncate();
  RefPtr<Document> document = GetDocument();
  if (NS_WARN_IF(!document)) {
    return NS_ERROR_NOT_INITIALIZED;
  }
  RefPtr<Element> head = document->GetHeadElement();
  if (NS_WARN_IF(!head)) {
    return NS_ERROR_FAILURE;
  }
  ErrorResult error;
  head->GetInnerHTML(aOutput, error);
  return error.StealNSResult();
}

NS_IMETHODIMP HTMLEditor::ReplaceHeadContentsWithHTML(
    const nsAString& aSourceToInsert) {
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP HTMLEditor::CreateElementWithDefaults(const nsAString& aTagName,
                                                    nsIDOMElement** aReturn) {
  NS_ENSURE_ARG_POINTER(aReturn);
  *aReturn = nullptr;
  RefPtr<Element> element;
  nsresult rv = CreateElementWithDefaults(aTagName, getter_AddRefs(element));
  if (NS_FAILED(rv)) {
    return rv;
  }
  return NodeToDOM52(element, aReturn);
}

NS_IMETHODIMP HTMLEditor::InsertLinkAroundSelection(
    nsIDOMElement* aAnchorElement) {
  RefPtr<Element> anchorElement = ElementFromDOM52(aAnchorElement);
  return InsertLinkAroundSelection(anchorElement);
}

NS_IMETHODIMP HTMLEditor::SetBodyAttribute(const nsAString& aAttr,
                                           const nsAString& aValue) {
  RefPtr<Element> rootElement = GetRoot();
  if (NS_WARN_IF(!rootElement)) {
    return NS_ERROR_NOT_INITIALIZED;
  }
  AutoEditActionDataSetter editActionData(*this, EditAction::eSetAttribute);
  nsresult rv = editActionData.CanHandleAndMaybeDispatchBeforeInputEvent();
  if (NS_FAILED(rv)) {
    return EditorBase::ToGenericNSResult(rv);
  }
  RefPtr<nsAtom> attribute = NS_Atomize(aAttr);
  rv = SetAttributeWithTransaction(*rootElement, *attribute, aValue);
  return EditorBase::ToGenericNSResult(rv);
}

NS_IMETHODIMP HTMLEditor::GetLinkedObjects(nsIArray** aNodeList) {
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP HTMLEditor::AddInsertionListener(nsIContentFilter* aFilter) {
  NS_ENSURE_TRUE(aFilter, NS_ERROR_NULL_POINTER);
  if (!mContentFilters52.Contains(aFilter)) {
    mContentFilters52.AppendElement(*aFilter);
  }
  return NS_OK;
}

NS_IMETHODIMP HTMLEditor::RemoveInsertionListener(nsIContentFilter* aFilter) {
  NS_ENSURE_TRUE(aFilter, NS_ERROR_FAILURE);
  mContentFilters52.RemoveElement(aFilter);
  return NS_OK;
}

NS_IMETHODIMP HTMLEditor::CreateAnonymousElement(const nsAString& aTag,
                                                 nsIDOMNode* aParentNode,
                                                 const nsAString& aAnonClass,
                                                 bool aIsCreatedHidden,
                                                 nsIDOMElement** aReturn) {
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP HTMLEditor::GetSelectionContainer(nsIDOMElement** aReturn) {
  NS_ENSURE_ARG_POINTER(aReturn);
  *aReturn = nullptr;
  AutoEditActionDataSetter editActionData(*this, EditAction::eNotEditing);
  if (NS_WARN_IF(!editActionData.CanHandle())) {
    return NS_ERROR_NOT_INITIALIZED;
  }
  return NodeToDOM52(GetSelectionContainerElement(), aReturn);
}

NS_IMETHODIMP HTMLEditor::CheckSelectionStateForAnonymousButtons(
    nsISelection* aSelection) {
  return CheckSelectionStateForAnonymousButtons();
}

NS_IMETHODIMP HTMLEditor::IsAnonymousElement(nsIDOMElement* aElement,
                                             bool* aReturn) {
  RefPtr<Element> element = ElementFromDOM52(aElement);
  return IsAnonymousElement(element, aReturn);
}

NS_IMETHODIMP_(Element*) HTMLEditor::GetActiveEditingHost() {
  AutoEditActionDataSetter editActionData(*this, EditAction::eNotEditing);
  if (NS_WARN_IF(!editActionData.CanHandle())) {
    return nullptr;
  }
  return ComputeEditingHost();
}

/*****************************************************************************
 * nsIHTMLObjectResizer (52)
 *****************************************************************************/

NS_IMETHODIMP HTMLEditor::GetResizedObject(nsIDOMElement** aResizedObject) {
  NS_ENSURE_ARG_POINTER(aResizedObject);
  return NodeToDOM52(mResizedObject, aResizedObject);
}

NS_IMETHODIMP HTMLEditor::ShowResizers(nsIDOMElement* aResizedElement) {
  RefPtr<Element> element = ElementFromDOM52(aResizedElement);
  if (NS_WARN_IF(!element)) {
    return NS_ERROR_NULL_POINTER;
  }
  AutoEditActionDataSetter editActionData(*this, EditAction::eNotEditing);
  if (NS_WARN_IF(!editActionData.CanHandle())) {
    return NS_ERROR_NOT_INITIALIZED;
  }
  return ShowResizersInternal(*element);
}

NS_IMETHODIMP HTMLEditor::MouseDown(int32_t aX, int32_t aY,
                                    nsIDOMElement* aTarget,
                                    nsIDOMEvent* aMouseEvent) {
  RefPtr<Element> target = ElementFromDOM52(aTarget);
  RefPtr<Event> event = do_QueryObject(aMouseEvent);
  RefPtr<MouseEvent> mouseEvent = event ? event->AsMouseEvent() : nullptr;
  if (NS_WARN_IF(!target) || NS_WARN_IF(!mouseEvent)) {
    return NS_ERROR_INVALID_ARG;
  }
  return StartToDragResizerOrHandleDragGestureOnGrabber(*mouseEvent, *target);
}

NS_IMETHODIMP HTMLEditor::MouseUp(int32_t aX, int32_t aY,
                                  nsIDOMElement* aTarget) {
  return StopDraggingResizerOrGrabberAt(CSSIntPoint(aX, aY));
}

NS_IMETHODIMP HTMLEditor::MouseMove(nsIDOMEvent* aMouseEvent) {
  RefPtr<Event> event = do_QueryObject(aMouseEvent);
  RefPtr<MouseEvent> mouseEvent = event ? event->AsMouseEvent() : nullptr;
  if (NS_WARN_IF(!mouseEvent)) {
    return NS_ERROR_INVALID_ARG;
  }
  return UpdateResizerOrGrabberPositionTo(
      RoundedToInt(mouseEvent->ClientPoint()));
}

NS_IMETHODIMP HTMLEditor::AddObjectResizeEventListener(
    nsIHTMLObjectResizeListener* aListener) {
  NS_ENSURE_ARG_POINTER(aListener);
  if (!mObjectResizeEventListeners52.Contains(aListener)) {
    mObjectResizeEventListeners52.AppendElement(*aListener);
  }
  return NS_OK;
}

NS_IMETHODIMP HTMLEditor::RemoveObjectResizeEventListener(
    nsIHTMLObjectResizeListener* aListener) {
  NS_ENSURE_ARG_POINTER(aListener);
  mObjectResizeEventListeners52.RemoveElement(aListener);
  return NS_OK;
}

/*****************************************************************************
 * nsIHTMLAbsPosEditor (52)
 *****************************************************************************/

NS_IMETHODIMP HTMLEditor::GetSelectionContainerAbsolutelyPositioned(
    bool* aResult) {
  NS_ENSURE_ARG_POINTER(aResult);
  AutoEditActionDataSetter editActionData(*this, EditAction::eNotEditing);
  if (NS_WARN_IF(!editActionData.CanHandle())) {
    return NS_ERROR_NOT_INITIALIZED;
  }
  RefPtr<Element> container = GetAbsolutelyPositionedSelectionContainer();
  *aResult = !!container;
  return NS_OK;
}

NS_IMETHODIMP HTMLEditor::GetPositionedElement(
    nsIDOMElement** aPositionedElement) {
  NS_ENSURE_ARG_POINTER(aPositionedElement);
  return NodeToDOM52(mAbsolutelyPositionedObject, aPositionedElement);
}

NS_IMETHODIMP HTMLEditor::GetAbsolutelyPositionedSelectionContainer(
    nsIDOMElement** aResult) {
  NS_ENSURE_ARG_POINTER(aResult);
  *aResult = nullptr;
  AutoEditActionDataSetter editActionData(*this, EditAction::eNotEditing);
  if (NS_WARN_IF(!editActionData.CanHandle())) {
    return NS_ERROR_NOT_INITIALIZED;
  }
  RefPtr<Element> container = GetAbsolutelyPositionedSelectionContainer();
  return NodeToDOM52(container, aResult);
}

NS_IMETHODIMP HTMLEditor::AbsolutePositionSelection(bool aEnabled) {
  nsresult rv = SetSelectionToAbsoluteOrStaticAsAction(aEnabled);
  return EditorBase::ToGenericNSResult(rv);
}

NS_IMETHODIMP HTMLEditor::RelativeChangeZIndex(int32_t aChange) {
  nsresult rv = AddZIndexAsAction(aChange);
  return EditorBase::ToGenericNSResult(rv);
}

NS_IMETHODIMP HTMLEditor::AbsolutelyPositionElement(nsIDOMElement* aElement,
                                                    bool aEnabled) {
  RefPtr<Element> element = ElementFromDOM52(aElement);
  if (NS_WARN_IF(!element)) {
    return NS_ERROR_INVALID_ARG;
  }
  AutoEditActionDataSetter editActionData(
      *this, EditAction::eSetPositionToAbsoluteOrStatic);
  nsresult rv = editActionData.CanHandleAndMaybeDispatchBeforeInputEvent();
  if (NS_FAILED(rv)) {
    return EditorBase::ToGenericNSResult(rv);
  }
  AutoPlaceholderBatch treatAsOneTransaction(
      *this, ScrollSelectionIntoView::Yes, __FUNCTION__);
  rv = SetPositionToAbsoluteOrStatic(*element, aEnabled);
  return EditorBase::ToGenericNSResult(rv);
}

NS_IMETHODIMP HTMLEditor::SetElementPosition(nsIDOMElement* aElement,
                                             int32_t aX, int32_t aY) {
  RefPtr<Element> element = ElementFromDOM52(aElement);
  RefPtr<nsStyledElement> styledElement =
      nsStyledElement::FromNodeOrNull(element);
  if (NS_WARN_IF(!styledElement)) {
    return NS_ERROR_INVALID_ARG;
  }
  AutoEditActionDataSetter editActionData(
      *this, EditAction::eSetPositionToAbsoluteOrStatic);
  nsresult rv = editActionData.CanHandleAndMaybeDispatchBeforeInputEvent();
  if (NS_FAILED(rv)) {
    return EditorBase::ToGenericNSResult(rv);
  }
  AutoPlaceholderBatch treatAsOneTransaction(
      *this, ScrollSelectionIntoView::Yes, __FUNCTION__);
  rv = SetTopAndLeftWithTransaction(*styledElement, aX, aY);
  return EditorBase::ToGenericNSResult(rv);
}

NS_IMETHODIMP HTMLEditor::GetElementZIndex(nsIDOMElement* aElement,
                                           int32_t* aZIndex) {
  NS_ENSURE_ARG_POINTER(aZIndex);
  RefPtr<Element> element = ElementFromDOM52(aElement);
  if (NS_WARN_IF(!element)) {
    return NS_ERROR_INVALID_ARG;
  }
  AutoEditActionDataSetter editActionData(*this, EditAction::eNotEditing);
  if (NS_WARN_IF(!editActionData.CanHandle())) {
    return NS_ERROR_NOT_INITIALIZED;
  }
  *aZIndex = GetZIndex(*element);
  return NS_OK;
}

NS_IMETHODIMP HTMLEditor::SetElementZIndex(nsIDOMElement* aElement,
                                           int32_t aZorder) {
  RefPtr<Element> element = ElementFromDOM52(aElement);
  RefPtr<nsStyledElement> styledElement =
      nsStyledElement::FromNodeOrNull(element);
  if (NS_WARN_IF(!styledElement)) {
    return NS_ERROR_INVALID_ARG;
  }
  AutoEditActionDataSetter editActionData(
      *this, EditAction::eIncreaseOrDecreaseZIndex);
  nsresult rv = editActionData.CanHandleAndMaybeDispatchBeforeInputEvent();
  if (NS_FAILED(rv)) {
    return EditorBase::ToGenericNSResult(rv);
  }
  AutoPlaceholderBatch treatAsOneTransaction(
      *this, ScrollSelectionIntoView::Yes, __FUNCTION__);
  rv = SetZIndexWithTransaction(*styledElement, aZorder);
  return EditorBase::ToGenericNSResult(rv);
}

NS_IMETHODIMP HTMLEditor::RelativeChangeElementZIndex(nsIDOMElement* aElement,
                                                      int32_t aChange,
                                                      int32_t* aResult) {
  NS_ENSURE_ARG_POINTER(aResult);
  RefPtr<Element> element = ElementFromDOM52(aElement);
  RefPtr<nsStyledElement> styledElement =
      nsStyledElement::FromNodeOrNull(element);
  if (NS_WARN_IF(!styledElement)) {
    return NS_ERROR_INVALID_ARG;
  }
  AutoEditActionDataSetter editActionData(
      *this, EditAction::eIncreaseOrDecreaseZIndex);
  nsresult rv = editActionData.CanHandleAndMaybeDispatchBeforeInputEvent();
  if (NS_FAILED(rv)) {
    return EditorBase::ToGenericNSResult(rv);
  }
  AutoPlaceholderBatch treatAsOneTransaction(
      *this, ScrollSelectionIntoView::Yes, __FUNCTION__);
  Result<int32_t, nsresult> result =
      AddZIndexWithTransaction(*styledElement, aChange);
  if (result.isErr()) {
    return EditorBase::ToGenericNSResult(result.unwrapErr());
  }
  *aResult = result.unwrap();
  return NS_OK;
}

NS_IMETHODIMP HTMLEditor::ShowGrabberOnElement(nsIDOMElement* aElement) {
  RefPtr<Element> element = ElementFromDOM52(aElement);
  if (NS_WARN_IF(!element)) {
    return NS_ERROR_NULL_POINTER;
  }
  AutoEditActionDataSetter editActionData(*this, EditAction::eNotEditing);
  if (NS_WARN_IF(!editActionData.CanHandle())) {
    return NS_ERROR_NOT_INITIALIZED;
  }
  return ShowGrabberInternal(*element);
}

NS_IMETHODIMP HTMLEditor::HideGrabber() {
  AutoEditActionDataSetter editActionData(*this, EditAction::eNotEditing);
  if (NS_WARN_IF(!editActionData.CanHandle())) {
    return NS_ERROR_NOT_INITIALIZED;
  }
  HideGrabberInternal();
  return NS_OK;
}

NS_IMETHODIMP HTMLEditor::RefreshGrabber() {
  AutoEditActionDataSetter editActionData(*this, EditAction::eNotEditing);
  if (NS_WARN_IF(!editActionData.CanHandle())) {
    return NS_ERROR_NOT_INITIALIZED;
  }
  return RefreshGrabberInternal();
}

/*****************************************************************************
 * nsIHTMLInlineTableEditor (52)
 *****************************************************************************/

NS_IMETHODIMP HTMLEditor::ShowInlineTableEditingUI(nsIDOMElement* aCell) {
  RefPtr<Element> cellElement = ElementFromDOM52(aCell);
  if (NS_WARN_IF(!cellElement) ||
      NS_WARN_IF(!HTMLEditUtils::IsTableCellElement(*cellElement))) {
    return NS_ERROR_INVALID_ARG;
  }
  AutoEditActionDataSetter editActionData(*this, EditAction::eNotEditing);
  if (NS_WARN_IF(!editActionData.CanHandle())) {
    return NS_ERROR_NOT_INITIALIZED;
  }
  return ShowInlineTableEditingUIInternal(*cellElement);
}

NS_IMETHODIMP HTMLEditor::HideInlineTableEditingUI() {
  HideInlineTableEditingUIInternal();
  return NS_OK;
}

NS_IMETHODIMP HTMLEditor::DoInlineTableEditingAction(
    nsIDOMElement* aUIAnonymousElement) {
  RefPtr<Element> element = ElementFromDOM52(aUIAnonymousElement);
  if (NS_WARN_IF(!element)) {
    return NS_ERROR_NULL_POINTER;
  }
  return DoInlineTableEditingAction(*element);
}

NS_IMETHODIMP HTMLEditor::RefreshInlineTableEditingUI() {
  AutoEditActionDataSetter editActionData(*this, EditAction::eNotEditing);
  if (NS_WARN_IF(!editActionData.CanHandle())) {
    return NS_ERROR_NOT_INITIALIZED;
  }
  return RefreshInlineTableEditingUIInternal();
}

/*****************************************************************************
 * nsIEditorMailSupport (52)
 *****************************************************************************/

NS_IMETHODIMP HTMLEditor::PasteAsQuotation(int32_t aSelectionType) {
  nsresult rv = PasteAsQuotationAsAction(
      static_cast<nsIClipboard153::ClipboardType>(aSelectionType),
      DispatchPasteEvent::Yes);
  return EditorBase::ToGenericNSResult(rv);
}

NS_IMETHODIMP HTMLEditor::InsertAsQuotation(const nsAString& aQuotedText,
                                            nsIDOMNode** aNode) {
  nsCOMPtr<nsINode> node;
  nsresult rv = InsertAsQuotation(aQuotedText, getter_AddRefs(node));
  if (NS_FAILED(rv)) {
    return rv;
  }
  if (!aNode) {
    return NS_OK;
  }
  return NodeToDOM52(node, aNode);
}

NS_IMETHODIMP HTMLEditor::PasteAsCitedQuotation(const nsAString& aCitation,
                                                int32_t aSelectionType) {
  return PasteAsQuotation(aSelectionType);
}

NS_IMETHODIMP HTMLEditor::InsertAsCitedQuotation(const nsAString& aQuotedText,
                                                 const nsAString& aCitation,
                                                 bool aInsertHTML,
                                                 nsIDOMNode** aNode) {
  nsCOMPtr<nsINode> node;
  nsresult rv = InsertAsCitedQuotation(aQuotedText, aCitation, aInsertHTML,
                                       getter_AddRefs(node));
  if (NS_FAILED(rv)) {
    return rv;
  }
  if (!aNode) {
    return NS_OK;
  }
  return NodeToDOM52(node, aNode);
}

NS_IMETHODIMP HTMLEditor::StripCites() { return NS_ERROR_NOT_IMPLEMENTED; }

NS_IMETHODIMP HTMLEditor::GetEmbeddedObjects(nsIArray** aNodeList) {
  return NS_ERROR_NOT_IMPLEMENTED;
}

/*****************************************************************************
 * nsITableEditor (52)
 *****************************************************************************/

NS_IMETHODIMP HTMLEditor::SelectBlockOfCells(nsIDOMElement* aStartCell,
                                             nsIDOMElement* aEndCell) {
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP HTMLEditor::SwitchTableCellHeaderType(nsIDOMElement* aSourceCell,
                                                    nsIDOMElement** aNewCell) {
  NS_ENSURE_ARG_POINTER(aNewCell);
  *aNewCell = nullptr;
  RefPtr<Element> sourceCell = ElementFromDOM52(aSourceCell);
  RefPtr<Element> newCell;
  nsresult rv =
      SwitchTableCellHeaderType(sourceCell, getter_AddRefs(newCell));
  if (NS_FAILED(rv)) {
    return rv;
  }
  return NodeToDOM52(newCell, aNewCell);
}

NS_IMETHODIMP HTMLEditor::NormalizeTable(nsIDOMElement* aTable) {
  RefPtr<Element> table = ElementFromDOM52(aTable);
  return NormalizeTable(table);
}

NS_IMETHODIMP HTMLEditor::GetCellIndexes(nsIDOMElement* aCell,
                                         int32_t* aRowIndex,
                                         int32_t* aColIndex) {
  RefPtr<Element> cell = ElementFromDOM52(aCell);
  return GetCellIndexes(cell, aRowIndex, aColIndex);
}

NS_IMETHODIMP HTMLEditor::GetTableSize(nsIDOMElement* aTable,
                                       int32_t* aRowCount,
                                       int32_t* aColCount) {
  RefPtr<Element> table = ElementFromDOM52(aTable);
  return GetTableSize(table, aRowCount, aColCount);
}

NS_IMETHODIMP HTMLEditor::GetCellAt(nsIDOMElement* aTable, int32_t aRowIndex,
                                    int32_t aColIndex, nsIDOMElement** aCell) {
  NS_ENSURE_ARG_POINTER(aCell);
  *aCell = nullptr;
  RefPtr<Element> table = ElementFromDOM52(aTable);
  RefPtr<Element> cell;
  nsresult rv = GetCellAt(table, aRowIndex, aColIndex, getter_AddRefs(cell));
  if (NS_FAILED(rv)) {
    return rv;
  }
  return NodeToDOM52(cell, aCell);
}

NS_IMETHODIMP HTMLEditor::GetCellDataAt(
    nsIDOMElement* aTable, int32_t aRowIndex, int32_t aColIndex,
    nsIDOMElement** aCell, int32_t* aStartRowIndex, int32_t* aStartColIndex,
    int32_t* aRowSpan, int32_t* aColSpan, int32_t* aActualRowSpan,
    int32_t* aActualColSpan, bool* aIsSelected) {
  NS_ENSURE_ARG_POINTER(aCell);
  *aCell = nullptr;
  RefPtr<Element> table = ElementFromDOM52(aTable);
  RefPtr<Element> cell;
  nsresult rv = GetCellDataAt(
      table, aRowIndex, aColIndex, getter_AddRefs(cell), aStartRowIndex,
      aStartColIndex, aRowSpan, aColSpan, aActualRowSpan, aActualColSpan,
      aIsSelected);
  if (NS_FAILED(rv)) {
    return rv;
  }
  return NodeToDOM52(cell, aCell);
}

NS_IMETHODIMP HTMLEditor::GetFirstRow(nsIDOMElement* aTableElement,
                                      nsIDOMNode** aRow) {
  NS_ENSURE_ARG_POINTER(aRow);
  *aRow = nullptr;
  RefPtr<Element> table = ElementFromDOM52(aTableElement);
  RefPtr<Element> row;
  nsresult rv = GetFirstRow(table, getter_AddRefs(row));
  if (NS_FAILED(rv)) {
    return rv;
  }
  return NodeToDOM52(row, aRow);
}

NS_IMETHODIMP HTMLEditor::GetNextRow(nsIDOMNode* aTableElement,
                                     nsIDOMNode** aRow) {
  NS_ENSURE_ARG_POINTER(aRow);
  *aRow = nullptr;
  RefPtr<Element> row = ElementFromDOM52(aTableElement);
  if (NS_WARN_IF(!row) || NS_WARN_IF(!row->IsHTMLElement(nsGkAtoms::tr))) {
    return NS_ERROR_INVALID_ARG;
  }
  AutoEditActionDataSetter editActionData(*this, EditAction::eNotEditing);
  if (NS_WARN_IF(!editActionData.CanHandle())) {
    return NS_ERROR_NOT_INITIALIZED;
  }
  Result<RefPtr<Element>, nsresult> nextRow = GetNextTableRowElement(*row);
  if (nextRow.isErr()) {
    return nextRow.unwrapErr();
  }
  RefPtr<Element> nextRowElement = nextRow.unwrap();
  if (!nextRowElement) {
    return NS_SUCCESS_EDITOR_ELEMENT_NOT_FOUND;
  }
  return NodeToDOM52(nextRowElement, aRow);
}

NS_IMETHODIMP HTMLEditor::SetSelectionAfterTableEdit(nsIDOMElement* aTable,
                                                     int32_t aRow,
                                                     int32_t aCol,
                                                     int32_t aDirection,
                                                     bool aSelected) {
  RefPtr<Element> table = ElementFromDOM52(aTable);
  AutoEditActionDataSetter editActionData(*this, EditAction::eNotEditing);
  if (NS_WARN_IF(!editActionData.CanHandle())) {
    return NS_ERROR_NOT_INITIALIZED;
  }
  SetSelectionAfterTableEdit(table, aRow, aCol, aDirection, aSelected);
  return NS_OK;
}

NS_IMETHODIMP HTMLEditor::GetSelectedOrParentTableElement(
    nsAString& aTagName, int32_t* aCount, nsIDOMElement** aElement) {
  NS_ENSURE_ARG_POINTER(aElement);
  *aElement = nullptr;
  RefPtr<Element> element;
  nsresult rv = GetSelectedOrParentTableElement(aTagName, aCount,
                                                getter_AddRefs(element));
  if (NS_FAILED(rv)) {
    return rv;
  }
  return NodeToDOM52(element, aElement);
}

NS_IMETHODIMP HTMLEditor::GetSelectedCellsType(nsIDOMElement* aElement,
                                               uint32_t* aSelectionType) {
  RefPtr<Element> element = ElementFromDOM52(aElement);
  return GetSelectedCellsType(element, aSelectionType);
}

NS_IMETHODIMP HTMLEditor::GetFirstSelectedCell(nsIDOMRange** aRange,
                                               nsIDOMElement** aCell) {
  NS_ENSURE_ARG_POINTER(aCell);
  *aCell = nullptr;
  if (aRange) {
    *aRange = nullptr;
  }
  AutoEditActionDataSetter editActionData(*this, EditAction::eNotEditing);
  if (NS_WARN_IF(!editActionData.CanHandle())) {
    return NS_ERROR_NOT_INITIALIZED;
  }
  mSelectedCellIndex52 = 0;
  if (!SelectionRef().RangeCount()) {
    return NS_ERROR_FAILURE;
  }
  RefPtr<nsRange> range = SelectionRef().GetRangeAt(0);
  if (NS_WARN_IF(!range)) {
    return NS_ERROR_FAILURE;
  }
  RefPtr<Element> cell =
      HTMLEditUtils::GetTableCellElementIfOnlyOneSelected(*range);
  if (!cell) {
    return NS_SUCCESS_EDITOR_ELEMENT_NOT_FOUND;
  }
  nsresult rv = NodeToDOM52(cell, aCell);
  if (NS_FAILED(rv)) {
    return rv;
  }
  if (aRange) {
    rv = CallQueryInterface(range.get(), aRange);
    if (NS_FAILED(rv)) {
      return rv;
    }
  }
  mSelectedCellIndex52 = 1;
  return NS_OK;
}

NS_IMETHODIMP HTMLEditor::GetFirstSelectedCellInTable(int32_t* aRowIndex,
                                                      int32_t* aColIndex,
                                                      nsIDOMElement** aCell) {
  NS_ENSURE_ARG_POINTER(aCell);
  *aCell = nullptr;
  RefPtr<Element> cell;
  nsresult rv =
      GetFirstSelectedCellInTable(aRowIndex, aColIndex, getter_AddRefs(cell));
  if (NS_FAILED(rv)) {
    return rv;
  }
  return NodeToDOM52(cell, aCell);
}

NS_IMETHODIMP HTMLEditor::GetNextSelectedCell(nsIDOMRange** aRange,
                                              nsIDOMElement** aCell) {
  NS_ENSURE_ARG_POINTER(aCell);
  *aCell = nullptr;
  if (aRange) {
    *aRange = nullptr;
  }
  AutoEditActionDataSetter editActionData(*this, EditAction::eNotEditing);
  if (NS_WARN_IF(!editActionData.CanHandle())) {
    return NS_ERROR_NOT_INITIALIZED;
  }
  const uint32_t rangeCount = SelectionRef().RangeCount();
  RefPtr<nsRange> range;
  RefPtr<Element> cell;
  for (; mSelectedCellIndex52 < rangeCount; mSelectedCellIndex52++) {
    range = SelectionRef().GetRangeAt(mSelectedCellIndex52);
    if (NS_WARN_IF(!range)) {
      return NS_ERROR_FAILURE;
    }
    cell = HTMLEditUtils::GetTableCellElementIfOnlyOneSelected(*range);
    if (cell) {
      break;
    }
  }
  if (!cell) {
    return NS_SUCCESS_EDITOR_ELEMENT_NOT_FOUND;
  }
  nsresult rv = NodeToDOM52(cell, aCell);
  if (NS_FAILED(rv)) {
    return rv;
  }
  if (aRange) {
    rv = CallQueryInterface(range.get(), aRange);
    if (NS_FAILED(rv)) {
      return rv;
    }
  }
  mSelectedCellIndex52++;
  return NS_OK;
}

}  // namespace mozilla
