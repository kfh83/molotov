/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "nsPK11TokenDB.h"

#include "PKCS11Token.h"
#include "ScopedNSSTypes.h"
#include "nsArray.h"
#include "nsCOMArray.h"
#include "nsIMutableArray.h"
#include "nsPromiseFlatString.h"
#include "nsString.h"

using namespace mozilla;

NS_IMPL_ISUPPORTS(nsPK11TokenDB, nsIPK11TokenDB)

NS_IMETHODIMP
nsPK11TokenDB::GetInternalKeyToken(nsIPK11Token** _retval) {
  NS_ENSURE_ARG_POINTER(_retval);

  UniquePK11SlotInfo slot(PK11_GetInternalKeySlot());
  if (!slot) {
    return NS_ERROR_FAILURE;
  }

  nsCOMPtr<nsIPK11Token> token = new PKCS11Token(slot.get());
  token.forget(_retval);
  return NS_OK;
}

NS_IMETHODIMP
nsPK11TokenDB::FindTokenByName(const nsACString& tokenName,
                               nsIPK11Token** _retval) {
  NS_ENSURE_ARG_POINTER(_retval);

  UniquePK11SlotInfo slot(
      PK11_FindSlotByName(PromiseFlatCString(tokenName).get()));
  if (slot) {
    nsCOMPtr<nsIPK11Token> token = new PKCS11Token(slot.get());
    token.forget(_retval);
    return NS_OK;
  }

  // 52 configured NSS with the localized internal token names; 153 only shows
  // them, so match the displayed name too.
  UniquePK11SlotList list(
      PK11_GetAllTokens(CKM_INVALID_MECHANISM, false, false, nullptr));
  if (!list) {
    return NS_ERROR_FAILURE;
  }
  for (PK11SlotListElement* le = PK11_GetFirstSafe(list.get()); le;
       le = PK11_GetNextSafe(list.get(), le, false)) {
    RefPtr<PKCS11Token> token = new PKCS11Token(le->slot);
    nsAutoCString name;
    if (NS_SUCCEEDED(token->GetTokenName(name)) && name.Equals(tokenName)) {
      PK11_FreeSlotListElement(list.get(), le);
      nsCOMPtr<nsIPK11Token> result = token.get();
      result.forget(_retval);
      return NS_OK;
    }
  }
  return NS_ERROR_FAILURE;
}

NS_IMETHODIMP
nsPK11TokenDB::ListTokens(nsISimpleEnumerator** _retval) {
  NS_ENSURE_ARG_POINTER(_retval);
  *_retval = nullptr;

  nsCOMPtr<nsIMutableArray> array = nsArrayBase::Create();

  UniquePK11SlotList list(
      PK11_GetAllTokens(CKM_INVALID_MECHANISM, false, false, nullptr));
  if (!list) {
    return NS_ERROR_FAILURE;
  }

  for (PK11SlotListElement* le = PK11_GetFirstSafe(list.get()); le;
       le = PK11_GetNextSafe(list.get(), le, false)) {
    nsCOMPtr<nsIPK11Token> token = new PKCS11Token(le->slot);
    nsresult rv = array->AppendElement(token, false);
    if (NS_FAILED(rv)) {
      return rv;
    }
  }

  return array->Enumerate(_retval);
}
