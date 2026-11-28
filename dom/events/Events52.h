/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef mozilla_dom_Events52_h_
#define mozilla_dom_Events52_h_

#include "nsID.h"
#include "nscore.h"

namespace mozilla::dom {

class DataTransfer;
class Event;
class PaintRequest;

// Firefox 52's nsIDOM*Event, nsIDOMDataTransfer and nsIDOMPaintRequest
// answered through tear-offs. Each returns NS_NOINTERFACE for IIDs the 52
// class of the object did not implement.
nsresult QueryEvent52(Event* aEvent, REFNSIID aIID, void** aResult);
nsresult QueryDataTransfer52(DataTransfer* aDataTransfer, REFNSIID aIID,
                             void** aResult);
nsresult QueryPaintRequest52(PaintRequest* aRequest, REFNSIID aIID,
                             void** aResult);

}  // namespace mozilla::dom

#endif  // mozilla_dom_Events52_h_
