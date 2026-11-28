/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "nsSemanticUnitScanner.h"

NS_IMPL_ISUPPORTS(nsSemanticUnitScanner, nsISemanticUnitScanner)

namespace {

enum WordBreakClass : uint8_t {
  kWbClassSpace = 0,
  kWbClassAlphaLetter,
  kWbClassPunct,
  kWbClassHanLetter,
  kWbClassKatakanaLetter,
  kWbClassHiraganaLetter,
  kWbClassHWKatakanaLetter,
  kWbClassThaiLetter
};

const int32_t kNeedMoreText = -1;

uint8_t GetClass(char16_t c) {
  if (c < 0x2E80) {
    if (0 == (0xFF80 & c)) {
      if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
        return kWbClassSpace;
      }
      if (('a' <= c && c <= 'z') || ('A' <= c && c <= 'Z') ||
          ('0' <= c && c <= '9')) {
        return kWbClassAlphaLetter;
      }
      return kWbClassPunct;
    }
    if (0x0E00 == (0xFF80 & c)) {
      return kWbClassThaiLetter;
    }
    if (c == 0x00A0) {
      return kWbClassSpace;
    }
    return kWbClassAlphaLetter;
  }
  if ((0x3400 <= c && c <= 0x9fff) || (0xf900 <= c && c <= 0xfaff)) {
    return kWbClassHanLetter;
  }
  if (0x30A0 <= c && c <= 0x30FF) {
    return kWbClassKatakanaLetter;
  }
  if (0x3040 <= c && c <= 0x309F) {
    return kWbClassHiraganaLetter;
  }
  if (0xFF60 <= c && c <= 0xFF9F) {
    return kWbClassHWKatakanaLetter;
  }
  return kWbClassAlphaLetter;
}

int32_t NextWord(const char16_t* aText, uint32_t aLen, uint32_t aPos) {
  uint32_t cur = aPos;
  if (cur == aLen) {
    return kNeedMoreText;
  }
  uint8_t c1 = GetClass(aText[cur]);
  for (cur++; cur < aLen; cur++) {
    if (GetClass(aText[cur]) != c1) {
      break;
    }
  }
  if (cur == aLen) {
    return kNeedMoreText;
  }
  return cur;
}

}  // namespace

NS_IMETHODIMP
nsSemanticUnitScanner::Start(const char* characterSet) { return NS_OK; }

NS_IMETHODIMP
nsSemanticUnitScanner::Next(const char16_t* text, int32_t length, int32_t pos,
                            bool isLastBuffer, int32_t* begin, int32_t* end,
                            bool* _retval) {
  while (true) {
    if (pos >= length) {
      *begin = pos;
      *end = pos;
      *_retval = false;
      return NS_OK;
    }
    NS_ENSURE_ARG_POINTER(text);

    uint8_t charClass = GetClass(text[pos]);

    // In Chinese, return one Han letter at a time.
    if (kWbClassHanLetter == charClass) {
      *begin = pos;
      *end = pos + 1;
      *_retval = true;
      return NS_OK;
    }

    int32_t next = NextWord(text, uint32_t(length), uint32_t(pos));
    if (next == kNeedMoreText) {
      *begin = pos;
      *end = isLastBuffer ? length : pos;
      *_retval = isLastBuffer;
      return NS_OK;
    }

    if (charClass == kWbClassSpace || charClass == kWbClassPunct) {
      pos = next;
      continue;
    }

    *begin = pos;
    *end = next;
    *_retval = true;
    return NS_OK;
  }
}
