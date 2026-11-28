/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef nsMemoryImpl_h__
#define nsMemoryImpl_h__

#include "nsIMemory.h"

// A static object: no constructor, destructor or instance members.
class nsMemoryImpl final : public nsIMemory {
 public:
  NS_IMETHOD QueryInterface(REFNSIID aIID, void** aResult) override;
  NS_IMETHOD_(MozExternalRefCountType) AddRef(void) override { return 1; }
  NS_IMETHOD_(MozExternalRefCountType) Release(void) override { return 1; }

  NS_DECL_NSIMEMORY

  static already_AddRefed<nsMemoryImpl> GetSingleton();
};

#endif  // nsMemoryImpl_h__
