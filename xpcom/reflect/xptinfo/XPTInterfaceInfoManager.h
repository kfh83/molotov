/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef mozilla_XPTInterfaceInfoManager_h_
#define mozilla_XPTInterfaceInfoManager_h_

#include "nsIInterfaceInfo.h"
#include "nsIInterfaceInfoManager.h"
#include "xptinfo.h"

namespace mozilla {

class XPTInterfaceInfoManager final : public nsIInterfaceInfoManager {
 public:
  NS_DECL_THREADSAFE_ISUPPORTS
  NS_DECL_NSIINTERFACEINFOMANAGER

  static already_AddRefed<XPTInterfaceInfoManager> Create();

  // The nsIInterfaceInfo for a typelib entry; nullptr for nullptr.
  static already_AddRefed<nsIInterfaceInfo> InfoFor(
      const nsXPTInterfaceInfo* aInfo);

 private:
  ~XPTInterfaceInfoManager() = default;
};

}  // namespace mozilla

#endif  // mozilla_XPTInterfaceInfoManager_h_
