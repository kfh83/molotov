/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef mozilla_dom_domsecurityipcutils_h
#define mozilla_dom_domsecurityipcutils_h

#include "ipc/EnumSerializer.h"
#include "nsIContentSecurityPolicy.h"
#include "nsILoadInfo.h"

namespace IPC {

// nsILoadInfo::HTTPSUpgradeTelemetryType over IPC.
template <>
struct ParamTraits<nsILoadInfo153::HTTPSUpgradeTelemetryType>
    : public ContiguousEnumSerializerInclusive<
          nsILoadInfo153::HTTPSUpgradeTelemetryType,
          nsILoadInfo153::HTTPSUpgradeTelemetryType::NOT_INITIALIZED,
          nsILoadInfo153::HTTPSUpgradeTelemetryType::SKIP_HTTPS_UPGRADE> {};

template <>
struct ParamTraits<nsILoadInfo153::SchemelessInputType>
    : public ContiguousEnumSerializerInclusive<
          nsILoadInfo153::SchemelessInputType,
          nsILoadInfo153::SchemelessInputType::SchemelessInputTypeUnset,
          nsILoadInfo153::SchemelessInputType::SchemelessInputTypeSchemeless> {};

template <>
struct ParamTraits<
    nsIContentSecurityPolicy153::RequireTrustedTypesForDirectiveState>
    : public ContiguousEnumSerializerInclusive<
          nsIContentSecurityPolicy153::RequireTrustedTypesForDirectiveState,
          nsIContentSecurityPolicy153::RequireTrustedTypesForDirectiveState::NONE,
          nsIContentSecurityPolicy153::RequireTrustedTypesForDirectiveState::
              ENFORCE> {};

}  // namespace IPC

#endif  // mozilla_dom_domsecurityipcutils_h
