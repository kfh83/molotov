/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

export function UnicodeNormalizer() {}

UnicodeNormalizer.prototype = {
  QueryInterface: ChromeUtils.generateQI(["nsIUnicodeNormalizer"]),

  NormalizeUnicodeNFD(aSrc, aDest) {
    aDest.value = aSrc.normalize("NFD");
  },
  NormalizeUnicodeNFC(aSrc, aDest) {
    aDest.value = aSrc.normalize("NFC");
  },
  NormalizeUnicodeNFKD(aSrc, aDest) {
    aDest.value = aSrc.normalize("NFKD");
  },
  NormalizeUnicodeNFKC(aSrc, aDest) {
    aDest.value = aSrc.normalize("NFKC");
  },
};
