/* -*- Mode: C++; tab-width: 2; indent-tabs-mode: nil; c-basic-offset: 2 -*- */
/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "nsPopupWindowManager.h"

#include "mozilla/Preferences.h"
#include "nsIPrincipal.h"
#include "nsServiceManagerUtils.h"

/**
 * The Popup Window Manager maintains popup window permissions by website.
 */

static const char kPopupDisablePref[] = "dom.disable_open_during_load";

nsPopupWindowManager::nsPopupWindowManager() : mPolicy(ALLOW_POPUP) {}

nsPopupWindowManager::~nsPopupWindowManager() = default;

NS_IMPL_ISUPPORTS(nsPopupWindowManager, nsIPopupWindowManager, nsIObserver,
                  nsISupportsWeakReference)

nsresult nsPopupWindowManager::Init() {
  mPermissionManager = do_GetService("@mozilla.org/permissionmanager;1");

  bool permission = mozilla::Preferences::GetBool(kPopupDisablePref, true);
  mPolicy = permission ? (uint32_t)DENY_POPUP : (uint32_t)ALLOW_POPUP;
  mozilla::Preferences::AddWeakObserver(this, kPopupDisablePref);

  return NS_OK;
}

NS_IMETHODIMP
nsPopupWindowManager::TestPermission(nsIPrincipal52* aPrincipal,
                                     uint32_t* aPermission) {
  NS_ENSURE_ARG_POINTER(aPrincipal);
  NS_ENSURE_ARG_POINTER(aPermission);

  uint32_t permit;
  *aPermission = mPolicy;

  if (mPermissionManager) {
    if (NS_SUCCEEDED(mPermissionManager->TestPermissionFromPrincipal(
            aPrincipal, "popup", &permit))) {
      if (permit == nsIPermissionManager::ALLOW_ACTION) {
        *aPermission = ALLOW_POPUP;
      } else if (permit == nsIPermissionManager::DENY_ACTION) {
        *aPermission = DENY_POPUP;
      }
    }
  }

  return NS_OK;
}

NS_IMETHODIMP
nsPopupWindowManager::Observe(nsISupports* aSubject, const char* aTopic,
                              const char16_t* aData) {
  bool permission = mozilla::Preferences::GetBool(kPopupDisablePref, true);
  mPolicy = permission ? (uint32_t)DENY_POPUP : (uint32_t)ALLOW_POPUP;
  return NS_OK;
}
