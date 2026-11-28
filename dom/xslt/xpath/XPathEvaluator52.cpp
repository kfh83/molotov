/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "mozilla/dom/XPathEvaluator52.h"

#include "mozilla/ErrorResult.h"
#include "mozilla/dom/Document.h"
#include "mozilla/dom/XPathEvaluator.h"
#include "mozilla/dom/XPathExpression.h"
#include "mozilla/dom/XPathResult.h"
#include "nsIDOMNode.h"
#include "nsINode.h"

namespace mozilla::dom {

NS_IMPL_ADDREF(XPathEvaluator52)
NS_IMPL_RELEASE(XPathEvaluator52)

NS_IMETHODIMP
XPathEvaluator52::QueryInterface(REFNSIID aIID, void** aResult) {
  if (aIID.Equals(NS_GET_IID(nsIDOMXPathEvaluator)) ||
      (!mOwner && aIID.Equals(NS_GET_IID(nsISupports)))) {
    NS_ADDREF_THIS();
    *aResult = static_cast<nsIDOMXPathEvaluator*>(this);
    return NS_OK;
  }
  if (mOwner) {
    return mOwner->QueryInterface(aIID, aResult);
  }
  *aResult = nullptr;
  return NS_NOINTERFACE;
}

XPathEvaluator52::XPathEvaluator52()
    : mEvaluator(MakeUnique<XPathEvaluator>(nullptr)) {}

XPathEvaluator52::XPathEvaluator52(Document* aDocument)
    : mOwner(static_cast<nsINode*>(aDocument)),
      mEvaluator(MakeUnique<XPathEvaluator>(aDocument)) {}

XPathEvaluator52::~XPathEvaluator52() = default;

NS_IMETHODIMP
XPathEvaluator52::Evaluate(const nsAString& aExpression,
                           nsIDOMNode* aContextNode, nsIDOMNode* aResolver,
                           uint16_t aType, nsISupports* aInResult,
                           nsISupports** aResult) {
  nsCOMPtr<nsINode> resolver = do_QueryInterface(aResolver);
  ErrorResult rv;
  UniquePtr<XPathExpression> expression =
      mEvaluator->CreateExpression(aExpression, resolver.get(), rv);
  if (rv.Failed()) {
    return rv.StealNSResult();
  }

  nsCOMPtr<nsINode> node = do_QueryInterface(aContextNode);
  if (!node) {
    return NS_ERROR_FAILURE;
  }

  RefPtr<XPathResult> result = expression->Evaluate(*node, aType, nullptr, rv);
  if (rv.Failed()) {
    return rv.StealNSResult();
  }
  *aResult = static_cast<nsIMutationObserver*>(result.forget().take());
  return NS_OK;
}

already_AddRefed<nsIDOMXPathEvaluator> NewXPathEvaluator52(Document* aDoc) {
  RefPtr<XPathEvaluator52> evaluator = new XPathEvaluator52(aDoc);
  return evaluator.forget();
}

}  // namespace mozilla::dom
