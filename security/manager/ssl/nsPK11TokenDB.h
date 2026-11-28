/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef nsPK11TokenDB_h
#define nsPK11TokenDB_h

#include "nsIPK11TokenDB.h"

class nsPK11TokenDB final : public nsIPK11TokenDB {
 public:
  NS_DECL_ISUPPORTS
  NS_DECL_NSIPK11TOKENDB

  nsPK11TokenDB() = default;

 private:
  ~nsPK11TokenDB() = default;
};

#define NS_PK11TOKENDB_CID \
  {0xb084a2ce, 0x1dd1, 0x11b2, {0xbf, 0x10, 0x83, 0x24, 0xf8, 0xe0, 0x65, 0xcc}}

#endif  // nsPK11TokenDB_h
