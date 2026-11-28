/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef _nsSound_h_
#define _nsSound_h_

#include "mozilla/StaticPtr.h"
#include "nsISound.h"
#include "nsIStreamLoader.h"

class nsSound final : public nsISound,
                      public nsISound153,
                      public nsIStreamLoaderObserver {
 public:
  static already_AddRefed<nsISound> GetInstance();

  NS_DECL_ISUPPORTS
  NS_DECL_NSISOUND
  NS_DECL_NSISTREAMLOADEROBSERVER

 private:
  ~nsSound();
  void PurgeLastSound();

  // The sound data play() handed to PlaySoundW, kept until it stops.
  uint8_t* mLastSound = nullptr;

  static mozilla::StaticRefPtr<nsISound> sInstance;
};

#endif /* _nsSound_h_ */
