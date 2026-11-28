/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "xpcAccessibleGeneric.h"

#include "xpcAccessibleDocument.h"
#include "nsIClassInfoImpl.h"

using namespace mozilla::a11y;

#define XPCACCESSIBLEGENERIC_CID                    \
  {0xa81b2d0c,                                      \
   0x120a,                                          \
   0x47b4,                                          \
   {0x9d, 0x31, 0x64, 0x0c, 0xd7, 0x7a, 0x4a, 0x21}}

////////////////////////////////////////////////////////////////////////////////
// nsISupports

// Class info so that script sees both nsIAccessible twins on every accessible.
NS_IMPL_CLASSINFO(xpcAccessibleGeneric, nullptr, 0, XPCACCESSIBLEGENERIC_CID)
NS_IMPL_CI_INTERFACE_GETTER(xpcAccessibleGeneric, nsIAccessible,
                            nsIAccessible153)

NS_INTERFACE_MAP_BEGIN(xpcAccessibleGeneric)
  NS_INTERFACE_MAP_ENTRY(nsIAccessible)
  NS_INTERFACE_MAP_ENTRY(nsIAccessible153)
  NS_INTERFACE_MAP_ENTRY_CONDITIONAL(nsIAccessibleSelectable,
                                     mSupportedIfaces & eSelectable)
  NS_INTERFACE_MAP_ENTRY_CONDITIONAL(nsIAccessibleValue,
                                     mSupportedIfaces & eValue)
  NS_INTERFACE_MAP_ENTRY_CONDITIONAL(nsIAccessibleHyperLink,
                                     mSupportedIfaces & eHyperLink)
  NS_INTERFACE_MAP_ENTRY_AMBIGUOUS(nsISupports, nsIAccessible)
  NS_IMPL_QUERY_CLASSINFO(xpcAccessibleGeneric)
NS_INTERFACE_MAP_END

NS_IMPL_ADDREF(xpcAccessibleGeneric)
NS_IMPL_RELEASE(xpcAccessibleGeneric)

xpcAccessibleGeneric::~xpcAccessibleGeneric() {
  if (!mIntl) {
    return;
  }

  xpcAccessibleDocument* xpcDoc = nullptr;
  if (mIntl->IsLocal()) {
    LocalAccessible* acc = mIntl->AsLocal();
    if (!acc->IsDoc() && !acc->IsApplication()) {
      xpcDoc = GetAccService()->GetXPCDocument(acc->Document());
      xpcDoc->NotifyOfShutdown(acc);
    }
  } else {
    RemoteAccessible* proxy = mIntl->AsRemote();
    if (!proxy->IsDoc()) {
      xpcDoc = GetAccService()->GetXPCDocument(proxy->Document());
      xpcDoc->NotifyOfShutdown(proxy);
    }
  }
}

////////////////////////////////////////////////////////////////////////////////
// nsIAccessible

LocalAccessible* xpcAccessibleGeneric::ToInternalAccessible() {
  return mIntl->AsLocal();
}

////////////////////////////////////////////////////////////////////////////////
// xpcAccessibleGeneric

void xpcAccessibleGeneric::Shutdown() { mIntl = nullptr; }
