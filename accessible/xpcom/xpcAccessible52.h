/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef mozilla_a11y_xpcAccessible52_h_
#define mozilla_a11y_xpcAccessible52_h_

#include <stdint.h>

#include "nsStringFwd.h"

namespace mozilla {
namespace a11y {

/**
 * Firefox 52 numbering of the role and event type constants, reported by the
 * restored 52 nsIAccessible, nsIAccessibleEvent and nsIAccessibilityService.
 * Roles 52 did not have map to the closest 52 role; event types 52 did not
 * have map to 0.
 */
uint32_t ToRole52(uint32_t aRole);
uint32_t ToEventType52(uint32_t aEventType);

// 153 has no virtual cursor event; the restored 52 one carries this type, past
// 153's last event type, through the 153 interface.
const uint32_t kEventVirtualCursorChanged153 = 0x002b;

void GetStringRole52(uint32_t aRole52, nsAString& aString);
void GetStringEventType52(uint32_t aEventType52, nsAString& aString);

}  // namespace a11y
}  // namespace mozilla

#endif
