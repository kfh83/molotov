/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "mozilla/dom/StyleSheetList.h"

#include "mozilla/dom/StyleSheetListBinding.h"
#include "nsINode.h"
#include "mozilla/StyleSheet.h"
#include "nsIDOMStyleSheet.h"
#include "nsIDOMStyleSheetList.h"

namespace mozilla::dom {

// Firefox 52's nsIDOMStyleSheetList, as a tear-off forwarding other IIDs.
class StyleSheetList52 final : public nsIDOMStyleSheetList {
 public:
  explicit StyleSheetList52(StyleSheetList* aList) : mList(aList) {}

  NS_DECL_CYCLE_COLLECTING_ISUPPORTS
  NS_DECL_CYCLE_COLLECTION_CLASS(StyleSheetList52)
  NS_DECL_NSIDOMSTYLESHEETLIST

 private:
  ~StyleSheetList52() = default;

  RefPtr<StyleSheetList> mList;
};

NS_IMPL_CYCLE_COLLECTION(StyleSheetList52, mList)
NS_IMPL_CYCLE_COLLECTING_ADDREF(StyleSheetList52)
NS_IMPL_CYCLE_COLLECTING_RELEASE(StyleSheetList52)

NS_INTERFACE_MAP_BEGIN_CYCLE_COLLECTION(StyleSheetList52)
  NS_INTERFACE_MAP_ENTRY(nsIDOMStyleSheetList)
NS_INTERFACE_MAP_END_AGGREGATED(mList)

NS_IMETHODIMP
StyleSheetList52::GetLength(uint32_t* aLength) {
  *aLength = mList->Length();
  return NS_OK;
}

NS_IMETHODIMP
StyleSheetList52::SlowItem(uint32_t aIndex, nsIDOMStyleSheet** aResult) {
  nsCOMPtr<nsIDOMStyleSheet> sheet = do_QueryInterface(mList->Item(aIndex));
  sheet.forget(aResult);
  return NS_OK;
}

NS_IMPL_CYCLE_COLLECTION_WRAPPERCACHE_0(StyleSheetList)

NS_INTERFACE_MAP_BEGIN_CYCLE_COLLECTION(StyleSheetList)
  NS_WRAPPERCACHE_INTERFACE_MAP_ENTRY
  NS_INTERFACE_MAP_ENTRY(nsIMutationObserver)
  NS_INTERFACE_MAP_ENTRY(nsISupports)
  NS_INTERFACE_MAP_ENTRY_TEAROFF(nsIDOMStyleSheetList,
                                 new StyleSheetList52(this))
NS_INTERFACE_MAP_END

NS_IMPL_CYCLE_COLLECTING_ADDREF(StyleSheetList)
NS_IMPL_CYCLE_COLLECTING_RELEASE(StyleSheetList)

/* virtual */
JSObject* StyleSheetList::WrapObject(JSContext* aCx,
                                     JS::Handle<JSObject*> aGivenProto) {
  return StyleSheetList_Binding::Wrap(aCx, this, aGivenProto);
}

void StyleSheetList::NodeWillBeDestroyed(nsINode* aNode) {
  mDocumentOrShadowRoot = nullptr;
}

StyleSheetList::StyleSheetList(DocumentOrShadowRoot& aScope)
    : mDocumentOrShadowRoot(&aScope) {
  SetEnabledCallbacks(nsIMutationObserver::kNodeWillBeDestroyed);
  mDocumentOrShadowRoot->AsNode().AddMutationObserver(this);
}

StyleSheetList::~StyleSheetList() {
  if (mDocumentOrShadowRoot) {
    mDocumentOrShadowRoot->AsNode().RemoveMutationObserver(this);
  }
}

}  // namespace mozilla::dom
