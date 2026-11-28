/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef mozilla_dom_XPathEvaluator52_h
#define mozilla_dom_XPathEvaluator52_h

#include "mozilla/UniquePtr.h"
#include "nsCOMPtr.h"
#include "nsIDOMXPathEvaluator.h"

namespace mozilla::dom {

class Document;
class XPathEvaluator;

// Firefox 52's nsIDOMXPathEvaluator, served by the XPath evaluator component
// and, as a tear-off, by documents.
class XPathEvaluator52 final : public nsIDOMXPathEvaluator {
 public:
  NS_DECL_ISUPPORTS
  NS_DECL_NSIDOMXPATHEVALUATOR

  XPathEvaluator52();
  explicit XPathEvaluator52(Document* aDocument);

 private:
  ~XPathEvaluator52();

  nsCOMPtr<nsISupports> mOwner;
  UniquePtr<XPathEvaluator> mEvaluator;
};

already_AddRefed<nsIDOMXPathEvaluator> NewXPathEvaluator52(Document* aDoc);

}  // namespace mozilla::dom

#endif  // mozilla_dom_XPathEvaluator52_h
