/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef mozilla_dom_DOMEventTarget52_h_
#define mozilla_dom_DOMEventTarget52_h_

#include "mozilla/AlreadyAddRefed.h"
#include "nsIDOMEventTarget.h"

namespace mozilla::dom {

class EventTarget;

// Firefox 52's nsIDOMEventTarget for aTarget: a tear-off whose QueryInterface
// forwards every other IID to aTarget.
already_AddRefed<nsIDOMEventTarget> NewDOMEventTarget52(EventTarget* aTarget);

}  // namespace mozilla::dom

#define NS_INTERFACE_MAP_ENTRY_NSIDOMEVENTTARGET_FROM_EVENTTARGET       \
  if (aIID.Equals(NS_GET_IID(nsIDOMEventTarget))) {                     \
    *aInstancePtr = mozilla::dom::NewDOMEventTarget52(                  \
                        static_cast<mozilla::dom::EventTarget*>(this))  \
                        .take();                                        \
    return NS_OK;                                                       \
  } else

#endif  // mozilla_dom_DOMEventTarget52_h_
