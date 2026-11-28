/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef nsStringBuffer_h__
#define nsStringBuffer_h__

#include "mozilla/StringBuffer.h"
#include "nsString.h"

// Firefox 52's name for mozilla::StringBuffer, with its string accessors.
class nsStringBuffer : public mozilla::StringBuffer {
 public:
  static nsStringBuffer* FromData(void* aData) {
    return static_cast<nsStringBuffer*>(mozilla::StringBuffer::FromData(aData));
  }

  void ToString(uint32_t aLen, nsAString& aStr) { aStr.Assign(this, aLen); }

  void ToString(uint32_t aLen, nsACString& aStr) { aStr.Assign(this, aLen); }
};

#endif  // nsStringBuffer_h__
