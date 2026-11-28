/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef DOM_BASE_NSOPENURIINFRAMEPARAMS_H_
#define DOM_BASE_NSOPENURIINFRAMEPARAMS_H_

#include "mozilla/BasePrincipal.h"
#include "mozilla/Maybe.h"
#include "nsCycleCollectionParticipant.h"
#include "nsFrameLoaderOwner.h"
#include "nsIBrowserDOMWindow.h"
#include "nsIPrincipal.h"
#include "nsIReferrerInfo.h"
#include "nsString.h"

class nsIContentSecurityPolicy;

namespace mozilla {
class OriginAttributes;
namespace dom {
class Element;
}  // namespace dom
}  // namespace mozilla

class nsOpenURIInFrameParams final : public nsIOpenURIInFrameParams,
                                     public nsIOpenURIInFrameParams153 {
 public:
  NS_DECL_CYCLE_COLLECTION_CLASS_AMBIGUOUS(nsOpenURIInFrameParams,
                                           nsIOpenURIInFrameParams153)
  NS_DECL_CYCLE_COLLECTING_ISUPPORTS_FINAL
  NS_DECL_NSIOPENURIINFRAMEPARAMS153

  // nsIOpenURIInFrameParams (Firefox 52); isPrivate's getter and
  // openerOriginAttributes are shared with the 153 twin.
  NS_IMETHOD GetReferrer(nsAString& aReferrer) override;
  NS_IMETHOD SetReferrer(const nsAString& aReferrer) override;
  NS_IMETHOD SetIsPrivate(bool aIsPrivate) override;

  explicit nsOpenURIInFrameParams(nsIOpenWindowInfo* aOpenWindowInfo,
                                  mozilla::dom::Element* aOpener);

 private:
  ~nsOpenURIInFrameParams();

  nsCOMPtr<nsIOpenWindowInfo> mOpenWindowInfo;
  RefPtr<mozilla::dom::Element> mOpenerBrowser;
  nsCOMPtr<nsIReferrerInfo> mReferrerInfo;
  nsCOMPtr<nsIPrincipal> mTriggeringPrincipal;
  nsCOMPtr<nsIPolicyContainer> mPolicyContainer;
  // Set through the 52 isPrivate setter; overrides the opener's attributes.
  mozilla::Maybe<bool> mIsPrivate;
};

#endif  // DOM_BASE_NSOPENURIINFRAMEPARAMS_H_
