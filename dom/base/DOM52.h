/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

/*
 * Firefox 52's nsIDOM* interfaces. DOM objects answer them through
 * cycle-collected tear-offs: each tear-off implements the 52 interface chain
 * of its object over the WebIDL-era C++ API and forwards every other IID
 * (nsISupports identity, nsWrapperCache, nsINode, ...) to the object.
 */

#ifndef mozilla_dom_DOM52_h
#define mozilla_dom_DOM52_h

#include "nsCOMPtr.h"
#include "nsCycleCollectionParticipant.h"
#include "nsIDOMCharacterData.h"
#include "nsIDOMDocument.h"
#include "nsIDOMElement.h"
#include "nsIDOMNode.h"
#include "nsIDOMText.h"
#include "nsINode.h"

class nsIDOMNodeList;
class nsIDOMRange;
class nsRange;

namespace mozilla::dom {

class Document;
class Element;
class NodeList;

// Whether aIID is one of the 52 interfaces DOM nodes answer through
// QueryDOM52Node.
bool IsDOM52NodeIID(const nsIID& aIID);

// Answers a 52 node interface for aNode with a new tear-off, or
// NS_NOINTERFACE when aNode didn't implement it in 52.
nsresult QueryDOM52Node(nsINode* aNode, const nsIID& aIID, void** aResult);

// Implemented by the HTML element tear-offs (dom/html/HTMLElements52.cpp):
// the tear-off of aElement's 52 HTML interface chain when aIID is part of it
// (or of the secondary 52 interfaces its 52 class implemented), else null.
already_AddRefed<nsISupports> NewHTMLElement52(Element* aElement,
                                               const nsIID& aIID);
// The nsIDOMHTMLDocument tear-off of an HTML document.
already_AddRefed<nsISupports> NewHTMLDocument52(Document* aDocument,
                                                const nsIID& aIID);
// The nsIDOMXULDocument tear-off of a XUL document.
already_AddRefed<nsISupports> NewXULDocument52(Document* aDocument,
                                               const nsIID& aIID);

// Converts a 153 object to the 52 interface its tear-off answers (null in,
// null out).
template <class I>
nsresult ReturnDOM52(nsISupports* aObject, I** aResult) {
  if (!aObject) {
    *aResult = nullptr;
    return NS_OK;
  }
  return aObject->QueryInterface(NS_GET_TEMPLATE_IID(I),
                                 reinterpret_cast<void**>(aResult));
}

nsRange* RangeFrom52(nsIDOMRange* aRange);
NodeList* NodeListFrom52(nsIDOMNodeList* aList);

class DOMNode52Impl {
 public:
  NS_DECL_NON_VIRTUAL_NSIDOMNODE

  nsINode* Node() const { return mNode; }

 protected:
  explicit DOMNode52Impl(nsINode* aNode) : mNode(aNode) {}
  ~DOMNode52Impl() = default;

 public:
  nsCOMPtr<nsINode> mNode;
};

class DOMElement52Impl : public DOMNode52Impl {
 public:
  NS_DECL_NON_VIRTUAL_NSIDOMELEMENT

  Element* GetElement() const;

 protected:
  explicit DOMElement52Impl(nsINode* aNode) : DOMNode52Impl(aNode) {}
};

class DOMCharacterData52Impl : public DOMNode52Impl {
 public:
  NS_DECL_NON_VIRTUAL_NSIDOMCHARACTERDATA

 protected:
  explicit DOMCharacterData52Impl(nsINode* aNode) : DOMNode52Impl(aNode) {}
};

class DOMText52Impl : public DOMCharacterData52Impl {
 public:
  NS_DECL_NON_VIRTUAL_NSIDOMTEXT

 protected:
  explicit DOMText52Impl(nsINode* aNode) : DOMCharacterData52Impl(aNode) {}
};

class DOMDocument52Impl : public DOMNode52Impl {
 public:
  NS_DECL_NON_VIRTUAL_NSIDOMDOCUMENT

  Document* Doc() const;

 protected:
  explicit DOMDocument52Impl(nsINode* aNode) : DOMNode52Impl(aNode) {}
};

}  // namespace mozilla::dom

#define NS_FORWARD_DOM52_NODE \
  NS_FORWARD_NSIDOMNODE(mozilla::dom::DOMNode52Impl::)
#define NS_FORWARD_DOM52_ELEMENT \
  NS_FORWARD_DOM52_NODE          \
  NS_FORWARD_NSIDOMELEMENT(mozilla::dom::DOMElement52Impl::)
#define NS_FORWARD_DOM52_CHARACTERDATA \
  NS_FORWARD_DOM52_NODE                \
  NS_FORWARD_NSIDOMCHARACTERDATA(mozilla::dom::DOMCharacterData52Impl::)
#define NS_FORWARD_DOM52_TEXT    \
  NS_FORWARD_DOM52_CHARACTERDATA \
  NS_FORWARD_NSIDOMTEXT(mozilla::dom::DOMText52Impl::)
#define NS_FORWARD_DOM52_DOCUMENT \
  NS_FORWARD_DOM52_NODE           \
  NS_FORWARD_NSIDOMDOCUMENT(mozilla::dom::DOMDocument52Impl::)

// Declares the nsISupports and cycle collection parts of a tear-off whose
// object is held in a member named mNode.
#define NS_DECL_DOM52_TEAROFF(_class)       \
 public:                                    \
  NS_DECL_CYCLE_COLLECTING_ISUPPORTS_FINAL  \
  NS_DECL_CYCLE_COLLECTION_CLASS(_class)    \
                                            \
 private:                                   \
  ~_class() = default;                      \
                                            \
 public:

// Followed by NS_INTERFACE_MAP_ENTRY lines for the tear-off's interfaces and
// NS_IMPL_DOM52_TEAROFF_END.
#define NS_IMPL_DOM52_TEAROFF_BEGIN(_class)     \
  NS_IMPL_CYCLE_COLLECTION(_class, mNode)       \
  NS_IMPL_CYCLE_COLLECTING_ADDREF(_class)       \
  NS_IMPL_CYCLE_COLLECTING_RELEASE(_class)      \
  NS_INTERFACE_MAP_BEGIN_CYCLE_COLLECTION(_class)
#define NS_IMPL_DOM52_TEAROFF_END NS_INTERFACE_MAP_END_AGGREGATED(mNode)

// Every nsINode QueryInterface map lists this entry.
#define NS_INTERFACE_MAP_ENTRY_DOM52_NODE(_node)                      \
  if (mozilla::dom::IsDOM52NodeIID(aIID)) {                           \
    return mozilla::dom::QueryDOM52Node(_node, aIID, aInstancePtr);   \
  } else

#endif  // mozilla_dom_DOM52_h
