/* -*- Mode: C++; tab-width: 2; indent-tabs-mode: nil; c-basic-offset: 2 -*- */
/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

// The 52 nsIEditor members (C++ nsIEditor52) adapted to the 153
// implementation, and the wrapper that lets a 52 nsIEditActionListener
// receive the 153 edit action notifications.

#include "EditorBase.h"

#include "EditAction.h"
#include "EditorUtils.h"
#include "HTMLEditor.h"
#include "TextEditor.h"
#include "mozilla/Encoding.h"
#include "mozilla/dom/CharacterData.h"
#include "mozilla/dom/Document.h"
#include "mozilla/dom/Element.h"
#include "mozilla/dom/Selection.h"
#include "nsCycleCollectionParticipant.h"
#include "nsIDOMCharacterData.h"
#include "nsIDOMDocument.h"
#include "nsIDOMElement.h"
#include "nsIDOMNode.h"
#include "nsIDocumentStateListener.h"
#include "nsIEditActionListener.h"
#include "nsIOutputStream.h"
#include "nsISelection.h"
#include "nsITransactionManager.h"
#include "nsITransferable.h"
#include "nsQueryObject.h"
#include "nsRange.h"
#include "nsReadableUtils.h"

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
static already_AddRefed<T52> NodeToDOM52(const nsINode* aNode) {
  if (!aNode) {
    return nullptr;
  }
  nsCOMPtr<T52> node = do_QueryInterface(const_cast<nsINode*>(aNode));
  return node.forget();
}

/*****************************************************************************
 * EditActionListener52: a 52 nsIEditActionListener seen as a 153 one.
 *
 * 153 notifies DidDeleteNode, DidJoinContents, DidInsertText, WillDeleteText
 * and WillDeleteRanges only; the other 52 notifications are not sent.
 *****************************************************************************/

#define EDITACTIONLISTENER52_IID                     \
  {0x5d3f6e0c,                                       \
   0x2b7a,                                           \
   0x4c1e,                                           \
   {0x9a, 0x61, 0x0f, 0x83, 0x2c, 0x4e, 0x7d, 0x15}}

class EditActionListener52 final : public nsIEditActionListener {
 public:
  NS_INLINE_DECL_STATIC_IID(EDITACTIONLISTENER52_IID)
  NS_DECL_CYCLE_COLLECTING_ISUPPORTS
  NS_DECL_CYCLE_COLLECTION_CLASS(EditActionListener52)
  NS_DECL_NSIEDITACTIONLISTENER

  EditActionListener52(EditorBase& aEditorBase,
                       nsIEditActionListener52& aListener)
      : mEditorBase(do_GetWeakReference(static_cast<nsIEditor*>(&aEditorBase))),
        mListener(&aListener) {}

  bool Wraps(nsIEditActionListener52* aListener) const {
    return SameCOMIdentity(mListener, aListener);
  }

 private:
  ~EditActionListener52() = default;

  nsWeakPtr mEditorBase;
  nsCOMPtr<nsIEditActionListener52> mListener;
};

NS_IMPL_CYCLE_COLLECTION(EditActionListener52, mListener)

NS_IMPL_CYCLE_COLLECTING_ADDREF(EditActionListener52)
NS_IMPL_CYCLE_COLLECTING_RELEASE(EditActionListener52)

NS_INTERFACE_MAP_BEGIN_CYCLE_COLLECTION(EditActionListener52)
  NS_INTERFACE_MAP_ENTRY(nsIEditActionListener)
  NS_INTERFACE_MAP_ENTRY(nsISupports)
  NS_INTERFACE_MAP_ENTRY_CONCRETE(EditActionListener52)
NS_INTERFACE_MAP_END

NS_IMETHODIMP EditActionListener52::DidDeleteNode(nsINode* aChild,
                                                  nsresult aResult) {
  nsCOMPtr<nsIDOMNode> child = NodeToDOM52<nsIDOMNode>(aChild);
  nsCOMPtr<nsIEditActionListener52> listener(mListener);
  return listener->DidDeleteNode(child, aResult);
}

NS_IMETHODIMP EditActionListener52::DidJoinContents(
    const EditorRawDOMPoint& aJoinedPoint, const nsINode* aRemovedNode) {
  // 52 joined the left node into the right one and removed the left node;
  // report the removed node as the left one and the kept one as the right.
  nsINode* keptNode = aJoinedPoint.GetContainer();
  nsCOMPtr<nsIDOMNode> leftNode = NodeToDOM52<nsIDOMNode>(aRemovedNode);
  nsCOMPtr<nsIDOMNode> rightNode = NodeToDOM52<nsIDOMNode>(keptNode);
  nsCOMPtr<nsIDOMNode> parent = NodeToDOM52<nsIDOMNode>(
      keptNode ? keptNode->GetParentNode() : nullptr);
  nsCOMPtr<nsIEditActionListener52> listener(mListener);
  return listener->DidJoinNodes(leftNode, rightNode, parent, NS_OK);
}

NS_IMETHODIMP EditActionListener52::DidInsertText(CharacterData* aTextNode,
                                                  int32_t aOffset,
                                                  const nsAString& aString,
                                                  nsresult aResult) {
  nsCOMPtr<nsIDOMCharacterData> textNode =
      NodeToDOM52<nsIDOMCharacterData>(aTextNode);
  nsCOMPtr<nsIEditActionListener52> listener(mListener);
  return listener->DidInsertText(textNode, aOffset, aString, aResult);
}

NS_IMETHODIMP EditActionListener52::WillDeleteText(CharacterData* aTextNode,
                                                   int32_t aOffset,
                                                   int32_t aLength) {
  nsCOMPtr<nsIDOMCharacterData> textNode =
      NodeToDOM52<nsIDOMCharacterData>(aTextNode);
  nsCOMPtr<nsIEditActionListener52> listener(mListener);
  return listener->WillDeleteText(textNode, aOffset, aLength);
}

NS_IMETHODIMP EditActionListener52::WillDeleteRanges(
    const nsTArray<RefPtr<nsRange>>& aRangesToDelete) {
  // 153 notifies the ranges of the selection it is about to delete; 52
  // notified the selection itself.
  nsCOMPtr<nsIEditor> editor = do_QueryReferent(mEditorBase);
  if (!editor) {
    return NS_OK;
  }
  RefPtr<Selection> selection;
  nsresult rv = editor->GetSelection(getter_AddRefs(selection));
  if (NS_FAILED(rv) || !selection) {
    return rv;
  }
  nsCOMPtr<nsISelection> selection52 =
      do_QueryInterface(static_cast<nsISupports*>(selection.get()));
  nsCOMPtr<nsIEditActionListener52> listener(mListener);
  return listener->WillDeleteSelection(selection52);
}

/*****************************************************************************
 * nsIEditor (52)
 *****************************************************************************/

NS_IMETHODIMP EditorBase::GetSelection(nsISelection** aSelection) {
  NS_ENSURE_ARG_POINTER(aSelection);
  *aSelection = nullptr;
  RefPtr<Selection> selection;
  nsresult rv = GetSelection(getter_AddRefs(selection));
  if (NS_FAILED(rv) || !selection) {
    return rv;
  }
  return CallQueryInterface(static_cast<nsISupports*>(selection.get()),
                            aSelection);
}

NS_IMETHODIMP EditorBase::Init(nsIDOMDocument* aDoc, nsIContent* aRoot,
                               nsISelectionController* aSelCon,
                               uint32_t aFlags,
                               const nsAString& aInitialValue) {
  // 153 editors are created and initialized by their owners (text controls,
  // the editing session); script can't initialize one.
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP EditorBase::SetAttributeOrEquivalent(
    nsIDOMElement* aElement, const nsAString& aSourceAttrName,
    const nsAString& aSourceAttrValue, bool aSuppressTransaction) {
  RefPtr<Element> element = ElementFromDOM52(aElement);
  if (NS_WARN_IF(!element)) {
    return NS_ERROR_NULL_POINTER;
  }
  return SetAttributeOrEquivalent(element, aSourceAttrName, aSourceAttrValue,
                                  aSuppressTransaction);
}

NS_IMETHODIMP EditorBase::RemoveAttributeOrEquivalent(
    nsIDOMElement* aElement, const nsAString& aSourceAttrName,
    bool aSuppressTransaction) {
  RefPtr<Element> element = ElementFromDOM52(aElement);
  if (NS_WARN_IF(!element)) {
    return NS_ERROR_NULL_POINTER;
  }
  return RemoveAttributeOrEquivalent(element, aSourceAttrName,
                                     aSuppressTransaction);
}

NS_IMETHODIMP EditorBase::PreDestroy(bool aDestroyingFrames) {
  if (mDidPreDestroy) {
    return NS_OK;
  }
  if (IsTextEditor()) {
    const RefPtr<TextEditor> textEditor = AsTextEditor();
    (void)textEditor->PreDestroy();
    return NS_OK;
  }
  const RefPtr<HTMLEditor> htmlEditor = AsHTMLEditor();
  htmlEditor->PreDestroy();
  return NS_OK;
}

NS_IMETHODIMP EditorBase::GetContentsMIMEType(char** aContentsMIMEType) {
  NS_ENSURE_ARG_POINTER(aContentsMIMEType);
  nsAutoString mimeType;
  nsresult rv = GetContentsMIMEType(mimeType);
  if (NS_FAILED(rv)) {
    return rv;
  }
  *aContentsMIMEType = ToNewCString(NS_ConvertUTF16toUTF8(mimeType));
  return NS_OK;
}

NS_IMETHODIMP EditorBase::SetContentsMIMEType(const char* aContentsMIMEType) {
  return SetContentsMIMEType(NS_ConvertUTF8toUTF16(
      aContentsMIMEType ? aContentsMIMEType : ""));
}

NS_IMETHODIMP EditorBase::GetDocument(nsIDOMDocument** aDocument) {
  NS_ENSURE_ARG_POINTER(aDocument);
  *aDocument = nullptr;
  if (NS_WARN_IF(!mDocument)) {
    return NS_ERROR_NOT_INITIALIZED;
  }
  return CallQueryInterface(ToSupports(mDocument), aDocument);
}

NS_IMETHODIMP EditorBase::GetRootElement(nsIDOMElement** aRootElement) {
  NS_ENSURE_ARG_POINTER(aRootElement);
  *aRootElement = nullptr;
  RefPtr<Element> rootElement;
  nsresult rv = GetRootElement(getter_AddRefs(rootElement));
  if (NS_FAILED(rv) || !rootElement) {
    return rv;
  }
  nsCOMPtr<nsIDOMElement> element = NodeToDOM52<nsIDOMElement>(rootElement);
  element.forget(aRootElement);
  return NS_OK;
}

NS_IMETHODIMP EditorBase::GetTransactionManager(
    nsITransactionManager** aTransactionManager) {
  NS_ENSURE_ARG_POINTER(aTransactionManager);
  if (!mTransactionManager) {
    *aTransactionManager = nullptr;
    return NS_ERROR_FAILURE;
  }
  nsCOMPtr<nsITransactionManager> transactionManager =
      static_cast<nsITransactionManager*>(mTransactionManager.get());
  transactionManager.forget(aTransactionManager);
  return NS_OK;
}

NS_IMETHODIMP EditorBase::SetTransactionManager(
    nsITransactionManager* aTransactionManager) {
  // 153 editors own their TransactionManager; it can't be replaced.
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP EditorBase::DoTransaction(nsITransaction* aTransaction) {
  if (NS_WARN_IF(!aTransaction)) {
    return NS_ERROR_INVALID_ARG;
  }
  AutoEditActionDataSetter editActionData(*this, EditAction::eUnknown);
  if (NS_WARN_IF(!editActionData.CanHandle())) {
    return NS_ERROR_NOT_INITIALIZED;
  }
  const RefPtr<EditorBase> kungFuDeathGrip(this);
  nsresult rv = kungFuDeathGrip->DoTransactionInternal(aTransaction);
  return EditorBase::ToGenericNSResult(rv);
}

NS_IMETHODIMP EditorBase::GetNumberOfUndoItems(int32_t* aNumberOfUndoItems) {
  NS_ENSURE_ARG_POINTER(aNumberOfUndoItems);
  *aNumberOfUndoItems = static_cast<int32_t>(NumberOfUndoItems());
  return NS_OK;
}

NS_IMETHODIMP EditorBase::GetNumberOfRedoItems(int32_t* aNumberOfRedoItems) {
  NS_ENSURE_ARG_POINTER(aNumberOfRedoItems);
  *aNumberOfRedoItems = static_cast<int32_t>(NumberOfRedoItems());
  return NS_OK;
}

NS_IMETHODIMP EditorBase::Undo(uint32_t aCount) {
  const RefPtr<EditorBase> kungFuDeathGrip(this);
  return kungFuDeathGrip->UndoAsAction(aCount);
}

NS_IMETHODIMP EditorBase::CanUndo(bool* aIsEnabled, bool* aCanUndo) {
  NS_ENSURE_ARG_POINTER(aIsEnabled);
  NS_ENSURE_ARG_POINTER(aCanUndo);
  *aIsEnabled = IsUndoRedoEnabled();
  *aCanUndo = CanUndo();
  return NS_OK;
}

NS_IMETHODIMP EditorBase::Redo(uint32_t aCount) {
  const RefPtr<EditorBase> kungFuDeathGrip(this);
  return kungFuDeathGrip->RedoAsAction(aCount);
}

NS_IMETHODIMP EditorBase::CanRedo(bool* aIsEnabled, bool* aCanRedo) {
  NS_ENSURE_ARG_POINTER(aIsEnabled);
  NS_ENSURE_ARG_POINTER(aCanRedo);
  *aIsEnabled = IsUndoRedoEnabled();
  *aCanRedo = CanRedo();
  return NS_OK;
}

NS_IMETHODIMP EditorBase::BeginPlaceHolderTransaction(nsIAtom* aName) {
  // 153 placeholder transactions take static atoms and live only inside one
  // edit action; batch the following transactions instead.
  const RefPtr<EditorBase> kungFuDeathGrip(this);
  return kungFuDeathGrip->BeginTransaction();
}

NS_IMETHODIMP EditorBase::EndPlaceHolderTransaction() {
  const RefPtr<EditorBase> kungFuDeathGrip(this);
  return kungFuDeathGrip->EndTransaction();
}

NS_IMETHODIMP EditorBase::ShouldTxnSetSelection(bool* aResult) {
  NS_ENSURE_ARG_POINTER(aResult);
  *aResult = AllowsTransactionsToChangeSelection();
  return NS_OK;
}

NS_IMETHODIMP EditorBase::SetShouldTxnSetSelection(bool aShould) {
  MakeThisAllowTransactionsToChangeSelection(aShould);
  return NS_OK;
}

NS_IMETHODIMP EditorBase::CanDelete(bool* aCanDelete) {
  NS_ENSURE_ARG_POINTER(aCanDelete);
  *aCanDelete = IsSelectionEditable() && CanDeleteSelection();
  return NS_OK;
}

NS_IMETHODIMP EditorBase::Paste(int32_t aSelectionType) {
  const RefPtr<EditorBase> kungFuDeathGrip(this);
  return kungFuDeathGrip->Paste(
      static_cast<nsIClipboard153::ClipboardType>(aSelectionType));
}

NS_IMETHODIMP EditorBase::PasteTransferable(nsITransferable* aTransferable) {
  nsCOMPtr<nsITransferable153> transferable = do_QueryInterface(aTransferable);
  if (NS_WARN_IF(!transferable)) {
    return NS_ERROR_INVALID_ARG;
  }
  const RefPtr<EditorBase> kungFuDeathGrip(this);
  return kungFuDeathGrip->PasteTransferable(transferable);
}

NS_IMETHODIMP EditorBase::CanPaste(int32_t aSelectionType, bool* aCanPaste) {
  return CanPaste(static_cast<nsIClipboard153::ClipboardType>(aSelectionType),
                  aCanPaste);
}

NS_IMETHODIMP EditorBase::CanPasteTransferable(nsITransferable* aTransferable,
                                               bool* aCanPaste) {
  NS_ENSURE_ARG_POINTER(aCanPaste);
  nsCOMPtr<nsITransferable153> transferable = do_QueryInterface(aTransferable);
  if (aTransferable && NS_WARN_IF(!transferable)) {
    return NS_ERROR_INVALID_ARG;
  }
  *aCanPaste = CanPasteTransferable(transferable);
  return NS_OK;
}

NS_IMETHODIMP EditorBase::SetAttribute(nsIDOMElement* aElement,
                                       const nsAString& aAttribute,
                                       const nsAString& aValue) {
  RefPtr<Element> element = ElementFromDOM52(aElement);
  const RefPtr<EditorBase> kungFuDeathGrip(this);
  return kungFuDeathGrip->SetAttribute(element, aAttribute, aValue);
}

NS_IMETHODIMP EditorBase::GetAttributeValue(nsIDOMElement* aElement,
                                            const nsAString& aAttribute,
                                            nsAString& aResultValue,
                                            bool* aResultIsSet) {
  NS_ENSURE_ARG_POINTER(aResultIsSet);
  *aResultIsSet = false;
  RefPtr<Element> element = ElementFromDOM52(aElement);
  if (!element) {
    return NS_OK;
  }
  element->GetAttribute(aAttribute, aResultValue);
  *aResultIsSet = element->HasAttribute(aAttribute);
  return NS_OK;
}

NS_IMETHODIMP EditorBase::RemoveAttribute(nsIDOMElement* aElement,
                                          const nsAString& aAttribute) {
  RefPtr<Element> element = ElementFromDOM52(aElement);
  const RefPtr<EditorBase> kungFuDeathGrip(this);
  return kungFuDeathGrip->RemoveAttribute(element, aAttribute);
}

NS_IMETHODIMP EditorBase::CloneAttribute(const nsAString& aAttribute,
                                         nsIDOMNode* aDestNode,
                                         nsIDOMNode* aSourceNode) {
  RefPtr<Element> destElement = ElementFromDOM52(aDestNode);
  RefPtr<Element> sourceElement = ElementFromDOM52(aSourceNode);
  if (NS_WARN_IF(!aDestNode) || NS_WARN_IF(!aSourceNode)) {
    return NS_ERROR_NULL_POINTER;
  }
  if (NS_WARN_IF(!destElement) || NS_WARN_IF(!sourceElement)) {
    return NS_ERROR_NO_INTERFACE;
  }

  AutoEditActionDataSetter editActionData(*this, EditAction::eSetAttribute);
  nsresult rv = editActionData.CanHandleAndMaybeDispatchBeforeInputEvent();
  if (NS_FAILED(rv)) {
    return EditorBase::ToGenericNSResult(rv);
  }

  RefPtr<nsAtom> attribute = NS_Atomize(aAttribute);
  const RefPtr<EditorBase> kungFuDeathGrip(this);
  rv = kungFuDeathGrip->CloneAttributeWithTransaction(*attribute, *destElement,
                                                      *sourceElement);
  return EditorBase::ToGenericNSResult(rv);
}

NS_IMETHODIMP EditorBase::CloneAttributes(nsIDOMNode* aDestNode,
                                          nsIDOMNode* aSourceNode) {
  RefPtr<Element> destElement = ElementFromDOM52(aDestNode);
  RefPtr<Element> sourceElement = ElementFromDOM52(aSourceNode);
  const RefPtr<EditorBase> kungFuDeathGrip(this);
  return kungFuDeathGrip->CloneAttributes(destElement, sourceElement);
}

NS_IMETHODIMP EditorBase::CreateNode(const nsAString& aTag,
                                     nsIDOMNode* aParent, int32_t aPosition,
                                     nsIDOMNode** aNewNode) {
  NS_ENSURE_ARG_POINTER(aNewNode);
  *aNewNode = nullptr;
  // 153 lets script insert nodes only into HTML editors.
  if (!IsHTMLEditor()) {
    return NS_ERROR_NOT_IMPLEMENTED;
  }
  nsCOMPtr<nsINode> parent = NodeFromDOM52(aParent);
  if (NS_WARN_IF(!parent) || NS_WARN_IF(aPosition < 0)) {
    return NS_ERROR_INVALID_ARG;
  }
  RefPtr<nsAtom> tag = NS_Atomize(aTag);
  RefPtr<Element> newElement = CreateHTMLContent(tag);
  if (NS_WARN_IF(!newElement)) {
    return NS_ERROR_FAILURE;
  }
  const RefPtr<EditorBase> kungFuDeathGrip(this);
  nsresult rv = kungFuDeathGrip->InsertNode(
      newElement, parent, static_cast<uint32_t>(aPosition), false, 0);
  if (NS_FAILED(rv)) {
    return rv;
  }
  nsCOMPtr<nsIDOMNode> newNode = NodeToDOM52<nsIDOMNode>(newElement);
  newNode.forget(aNewNode);
  return NS_OK;
}

NS_IMETHODIMP EditorBase::InsertNode(nsIDOMNode* aNode, nsIDOMNode* aParent,
                                     int32_t aPosition) {
  // 153 lets script insert nodes only into HTML editors.
  if (!IsHTMLEditor()) {
    return NS_ERROR_NOT_IMPLEMENTED;
  }
  nsCOMPtr<nsINode> node = NodeFromDOM52(aNode);
  nsCOMPtr<nsINode> parent = NodeFromDOM52(aParent);
  const RefPtr<EditorBase> kungFuDeathGrip(this);
  return kungFuDeathGrip->InsertNode(
      node, parent, static_cast<uint32_t>(std::max(aPosition, 0)), false, 0);
}

NS_IMETHODIMP EditorBase::SplitNode(nsIDOMNode* aExistingRightNode,
                                    int32_t aOffset,
                                    nsIDOMNode** aNewLeftNode) {
  // 153 splits nodes only inside its own edit sub-actions, with a different
  // direction (the new node is the right one).
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP EditorBase::JoinNodes(nsIDOMNode* aLeftNode,
                                    nsIDOMNode* aRightNode,
                                    nsIDOMNode* aParent) {
  // 153 joins nodes only inside its own edit sub-actions, keeping the left
  // node where 52 kept the right one.
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP EditorBase::DeleteNode(nsIDOMNode* aChild) {
  nsCOMPtr<nsINode> child = NodeFromDOM52(aChild);
  const RefPtr<EditorBase> kungFuDeathGrip(this);
  return kungFuDeathGrip->DeleteNode(child, false, 0);
}

NS_IMETHODIMP_(bool) EditorBase::OutputsMozDirty() {
  return static_cast<const EditorBase*>(this)->OutputsMozDirty();
}

NS_IMETHODIMP EditorBase::MarkNodeDirty(nsIDOMNode* aNode) {
  RefPtr<Element> element = ElementFromDOM52(aNode);
  if (!element) {
    // 52 marked elements only.
    return NS_OK;
  }
  const RefPtr<EditorBase> kungFuDeathGrip(this);
  return kungFuDeathGrip->MarkElementDirty(*element);
}

NS_IMETHODIMP EditorBase::SwitchTextDirection() {
  const RefPtr<EditorBase> kungFuDeathGrip(this);
  nsresult rv = kungFuDeathGrip->ToggleTextDirectionAsAction();
  return EditorBase::ToGenericNSResult(rv);
}

NS_IMETHODIMP EditorBase::OutputToStream(nsIOutputStream* aStream,
                                         const nsAString& aFormatType,
                                         const nsACString& aCharsetOverride,
                                         uint32_t aFlags) {
  NS_ENSURE_ARG_POINTER(aStream);
  nsAutoString output;
  nsresult rv = OutputToString(aFormatType, aFlags, output);
  if (NS_FAILED(rv)) {
    return rv;
  }

  const Encoding* encoding = nullptr;
  if (!aCharsetOverride.IsEmpty()) {
    encoding = Encoding::ForLabelNoReplacement(aCharsetOverride);
    if (NS_WARN_IF(!encoding)) {
      return NS_ERROR_INVALID_ARG;
    }
  } else if (mDocument) {
    encoding = mDocument->GetDocumentCharacterSet();
  } else {
    encoding = UTF_8_ENCODING;
  }
  nsAutoCString bytes;
  std::tie(rv, std::ignore) = encoding->Encode(output, bytes);
  if (NS_FAILED(rv)) {
    return rv;
  }

  const char* data = bytes.BeginReading();
  uint32_t remaining = bytes.Length();
  while (remaining) {
    uint32_t written = 0;
    rv = aStream->Write(data, remaining, &written);
    if (NS_FAILED(rv)) {
      return rv;
    }
    if (NS_WARN_IF(!written)) {
      return NS_ERROR_FAILURE;
    }
    data += written;
    remaining -= written;
  }
  return NS_OK;
}

NS_IMETHODIMP EditorBase::AddEditorObserver(nsIEditorObserver* aObserver) {
  NS_ENSURE_TRUE(aObserver, NS_ERROR_NULL_POINTER);
  if (!mEditorObservers52.Contains(aObserver)) {
    mEditorObservers52.AppendElement(*aObserver);
  }
  return NS_OK;
}

NS_IMETHODIMP EditorBase::RemoveEditorObserver(nsIEditorObserver* aObserver) {
  NS_ENSURE_TRUE(aObserver, NS_ERROR_FAILURE);
  mEditorObservers52.RemoveElement(aObserver);
  return NS_OK;
}

/*****************************************************************************
 * nsIEditorIMESupport and nsIPlaintextEditor (52)
 *****************************************************************************/

NS_IMETHODIMP EditorBase::GetPreferredIMEState(widget::IMEState* aState) {
  NS_ENSURE_ARG_POINTER(aState);
  Result<widget::IMEState, nsresult> state = GetPreferredIMEState();
  if (state.isErr()) {
    return state.unwrapErr();
  }
  *aState = state.unwrap();
  return NS_OK;
}

NS_IMETHODIMP EditorBase::GetTextLength(int32_t* aTextLength) {
  NS_ENSURE_ARG_POINTER(aTextLength);
  *aTextLength = 0;
  if (IsTextEditor()) {
    uint32_t length = 0;
    nsresult rv = AsTextEditor()->GetTextLength(&length);
    NS_ENSURE_SUCCESS(rv, rv);
    *aTextLength = static_cast<int32_t>(length);
    return NS_OK;
  }
  // 52 counted the editable text of the root element.
  Element* rootElement = GetRoot();
  if (!rootElement) {
    return NS_OK;
  }
  uint32_t totalLength = 0;
  for (nsIContent* content = rootElement; content;
       content = content->GetNextNode(rootElement)) {
    if (content->IsText() &&
        EditorUtils::IsEditableContent(*content, EditorType::HTML)) {
      totalLength += content->AsText()->TextDataLength();
    }
  }
  *aTextLength = static_cast<int32_t>(totalLength);
  return NS_OK;
}

NS_IMETHODIMP EditorBase::GetMaxTextLength(int32_t* aMaxTextLength) {
  NS_ENSURE_ARG_POINTER(aMaxTextLength);
  *aMaxTextLength = IsTextEditor() ? AsTextEditor()->MaxTextLength() : -1;
  return NS_OK;
}

NS_IMETHODIMP EditorBase::SetMaxTextLength(int32_t aMaxTextLength) {
  // TextEditor overrides this; 153 HTML editors have no text length limit.
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP EditorBase::GetWrapWidth(int32_t* aWrapWidth) {
  NS_ENSURE_ARG_POINTER(aWrapWidth);
  *aWrapWidth = WrapWidth();
  return NS_OK;
}

NS_IMETHODIMP EditorBase::SetWrapWidth(int32_t aWrapWidth) {
  // 153 text controls wrap through their frame's style.
  mWrapColumn = aWrapWidth;
  return NS_OK;
}

NS_IMETHODIMP EditorBase::SetWrapColumn(int32_t aWrapColumn) {
  mWrapColumn = aWrapColumn;
  return NS_OK;
}

NS_IMETHODIMP EditorBase::AddEditActionListener(
    nsIEditActionListener52* aListener) {
  if (NS_WARN_IF(!aListener)) {
    return NS_ERROR_INVALID_ARG;
  }
  for (const auto& listener : mActionListeners) {
    RefPtr<EditActionListener52> wrapper = do_QueryObject(listener.get());
    if (wrapper && wrapper->Wraps(aListener)) {
      return NS_OK;
    }
  }
  auto wrapper = MakeRefPtr<EditActionListener52>(*this, *aListener);
  return AddEditActionListener(static_cast<nsIEditActionListener*>(wrapper));
}

NS_IMETHODIMP EditorBase::RemoveEditActionListener(
    nsIEditActionListener52* aListener) {
  if (NS_WARN_IF(!aListener)) {
    return NS_ERROR_INVALID_ARG;
  }
  for (const auto& listener : mActionListeners.Clone()) {
    RefPtr<EditActionListener52> wrapper = do_QueryObject(listener.get());
    if (wrapper && wrapper->Wraps(aListener)) {
      return RemoveEditActionListener(listener.get());
    }
  }
  return NS_OK;
}

NS_IMETHODIMP EditorBase::AddDocumentStateListener(
    nsIDocumentStateListener* aListener) {
  if (NS_WARN_IF(!aListener)) {
    return NS_ERROR_INVALID_ARG;
  }
  if (!mDocStateListeners52.Contains(aListener)) {
    mDocStateListeners52.AppendElement(*aListener);
  }
  return NS_OK;
}

NS_IMETHODIMP EditorBase::RemoveDocumentStateListener(
    nsIDocumentStateListener* aListener) {
  if (NS_WARN_IF(!aListener)) {
    return NS_ERROR_INVALID_ARG;
  }
  mDocStateListeners52.RemoveElement(aListener);
  return NS_OK;
}

NS_IMETHODIMP EditorBase::DumpContentTree() {
#ifdef MOZ_DOM_LIST
  if (mRootElement) {
    mRootElement->List(stdout);
  }
#endif
  return NS_OK;
}

NS_IMETHODIMP EditorBase::DebugDumpContent() {
#ifdef MOZ_DOM_LIST
  if (mDocument) {
    if (Element* body = mDocument->GetBody()) {
      body->List();
    }
  }
#endif
  return NS_OK;
}

NS_IMETHODIMP EditorBase::DebugUnitTests(int32_t* aOutNumTests,
                                         int32_t* aOutNumTestsFailed) {
  // 52 ran no unit tests here either.
  NS_ENSURE_ARG_POINTER(aOutNumTests);
  NS_ENSURE_ARG_POINTER(aOutNumTestsFailed);
  *aOutNumTests = 0;
  *aOutNumTestsFailed = 0;
  return NS_OK;
}

NS_IMETHODIMP_(bool) EditorBase::IsModifiableNode(nsIDOMNode* aNode) {
  if (IsTextEditor()) {
    return true;
  }
  nsCOMPtr<nsINode> node = NodeFromDOM52(aNode);
  return !node || node->IsEditable();
}

NS_IMETHODIMP EditorBase::GetSuppressDispatchingInputEvent(bool* aSuppress) {
  NS_ENSURE_ARG_POINTER(aSuppress);
  *aSuppress = IsSuppressingDispatchingInputEvent();
  return NS_OK;
}

NS_IMETHODIMP EditorBase::SetSuppressDispatchingInputEvent(bool aSuppress) {
  SuppressDispatchingInputEvent(aSuppress);
  return NS_OK;
}

NS_IMETHODIMP EditorBase::GetIsInEditAction(bool* aIsInEditAction) {
  NS_ENSURE_ARG_POINTER(aIsInEditAction);
  *aIsInEditAction = IsEditActionDataAvailable();
  return NS_OK;
}

}  // namespace mozilla
