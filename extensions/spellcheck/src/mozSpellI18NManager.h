/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef mozSpellI18NManager_h__
#define mozSpellI18NManager_h__

#include "mozISpellI18NManager.h"

class mozSpellI18NManager final : public mozISpellI18NManager {
 public:
  NS_DECL_ISUPPORTS
  NS_DECL_MOZISPELLI18NMANAGER

  mozSpellI18NManager() = default;

 private:
  ~mozSpellI18NManager() = default;
};

#endif
