/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "PKCS11Module.h"

#include "PKCS11ModuleDB.h"
#include "PKCS11Slot.h"
#include "nsArrayEnumerator.h"
#include "nsCOMArray.h"
#include "nsComponentManagerUtils.h"
#include "nsNSSCertHelper.h"
#include "nsNSSComponent.h"
#include "nsPromiseFlatString.h"

using namespace mozilla::psm;

NS_IMPL_ISUPPORTS(PKCS11Module, nsIPKCS11Module, nsIPKCS11Module153)

PKCS11Module::PKCS11Module(SECMODModule* module) {
  MOZ_ASSERT(module);
  mModule.reset(SECMOD_ReferenceModule(module));
}

// Convert the UTF8 internal name of the module to how it should appear to the
// user. In most cases this involves simply passing back the module's name.
// However, the builtin roots module has a non-localized name internally that we
// must map to the localized version when we display it to the user.
static nsresult NormalizeModuleNameOut(const char* moduleNameIn,
                                       nsACString& moduleNameOut) {
  // Easy case: this isn't the builtin roots module.
  if (nsDependentCString(moduleNameIn) != kRootModuleName) {
    moduleNameOut.Assign(moduleNameIn);
    return NS_OK;
  }

  nsAutoString localizedRootModuleName;
  nsresult rv =
      GetPIPNSSBundleString("RootCertModuleName", localizedRootModuleName);
  if (NS_FAILED(rv)) {
    return rv;
  }
  moduleNameOut.Assign(NS_ConvertUTF16toUTF8(localizedRootModuleName));
  return NS_OK;
}

NS_IMETHODIMP
PKCS11Module::GetName(/*out*/ nsACString& name) {
  return NormalizeModuleNameOut(mModule->commonName, name);
}

NS_IMETHODIMP
PKCS11Module::GetLibName(/*out*/ nsACString& libName) {
  if (mModule->dllName) {
    libName = mModule->dllName;
  } else {
    libName.SetIsVoid(true);
  }
  return NS_OK;
}

NS_IMETHODIMP
PKCS11Module::GetSlots(nsTArray<RefPtr<nsIPKCS11Slot153>>& slots) {
  nsresult rv = CheckForSmartCardChanges();
  if (NS_FAILED(rv)) {
    return rv;
  }

  slots.Clear();

  // Access to mModule->slots must be protected by acquiring the secmod list
  // read lock.
  mozilla::AutoSECMODListReadLock lock;
  for (int i = 0; i < mModule->slotCount; i++) {
    if (mModule->slots[i]) {
      slots.AppendElement(new PKCS11Slot(mModule->slots[i]));
    }
  }

  return NS_OK;
}

// 52 configured NSS so the internal slots carried the localized names PSM
// reports; NSS now keeps its defaults and PKCS11Slot localizes them, so the
// 52 lookup also matches the names and token names the slots report.
static mozilla::UniquePK11SlotInfo FindSlotByReportedName(
    SECMODModule* aModule, const nsACString& aName) {
  mozilla::AutoSECMODListReadLock lock;
  for (int i = 0; i < aModule->slotCount; i++) {
    PK11SlotInfo* rawSlot = aModule->slots[i];
    if (!rawSlot) {
      continue;
    }
    RefPtr<PKCS11Slot> slot = new PKCS11Slot(rawSlot);
    nsAutoCString slotName;
    nsAutoCString tokenName;
    if ((NS_SUCCEEDED(slot->GetName(slotName)) && slotName.Equals(aName)) ||
        (NS_SUCCEEDED(slot->GetTokenName(tokenName)) &&
         tokenName.Equals(aName))) {
      return mozilla::UniquePK11SlotInfo(PK11_ReferenceSlot(rawSlot));
    }
  }
  return nullptr;
}

NS_IMETHODIMP
PKCS11Module::FindSlotByName(const nsACString& name,
                             /*out*/ nsIPKCS11Slot** _retval) {
  NS_ENSURE_ARG_POINTER(_retval);

  const nsCString& flatName = PromiseFlatCString(name);
  mozilla::UniquePK11SlotInfo slotInfo;
  mozilla::UniquePK11SlotList slotList(
      PK11_FindSlotsByNames(mModule->dllName, flatName.get() /*slotName*/,
                            nullptr /*tokenName*/, false));
  if (!slotList) {
    /* name must be the token name */
    slotList.reset(PK11_FindSlotsByNames(mModule->dllName, nullptr /*slotName*/,
                                         flatName.get() /*tokenName*/, false));
  }
  if (slotList && slotList->head && slotList->head->slot) {
    slotInfo.reset(PK11_ReferenceSlot(slotList->head->slot));
  }
  if (!slotInfo) {
    slotInfo = FindSlotByReportedName(mModule.get(), flatName);
  }
  if (!slotInfo) {
    // workaround - the builtin module has no name
    if (!flatName.EqualsLiteral("Root Certificates")) {
      // Give up.
      return NS_ERROR_FAILURE;
    }

    slotInfo.reset(PK11_ReferenceSlot(mModule->slots[0]));
  }

  nsCOMPtr<nsIPKCS11Slot> slot = new PKCS11Slot(slotInfo.get());
  slot.forget(_retval);
  return NS_OK;
}

NS_IMETHODIMP
PKCS11Module::ListSlots(nsISimpleEnumerator** _retval) {
  NS_ENSURE_ARG_POINTER(_retval);

  nsCOMArray<nsIPKCS11Slot> array;
  /* applications which allow new slot creation (which Firefox now does
   * since it uses the WaitForSlotEvent call) need to hold the
   * ModuleList Read lock to prevent the slot array from changing out
   * from under it. */
  mozilla::AutoSECMODListReadLock lock;
  for (int i = 0; i < mModule->slotCount; i++) {
    if (mModule->slots[i]) {
      array.AppendObject(new PKCS11Slot(mModule->slots[i]));
    }
  }

  return NS_NewArrayEnumerator(_retval, array, NS_GET_IID(nsIPKCS11Slot));
}

#if defined(NIGHTLY_BUILD) && !defined(MOZ_NO_SMART_CARDS)
nsresult PKCS11Module::GetModuleInfo(ModuleInfo& moduleInfo) {
  nsresult rv = CheckForSmartCardChanges();
  if (NS_FAILED(rv)) {
    return rv;
  }

  rv = GetName(moduleInfo.name());
  if (NS_FAILED(rv)) {
    return rv;
  }
  rv = GetLibName(moduleInfo.libName());
  if (NS_FAILED(rv)) {
    return rv;
  }

  moduleInfo.slots().Clear();
  // Access to mModule->slots must be protected by acquiring the secmod list
  // read lock.
  mozilla::AutoSECMODListReadLock lock;
  for (int i = 0; i < mModule->slotCount; i++) {
    if (mModule->slots[i]) {
      RefPtr slot = mozilla::MakeRefPtr<PKCS11Slot>(mModule->slots[i]);
      SlotInfo slotInfo;
      rv = slot->GetSlotInfo(slotInfo);
      if (NS_FAILED(rv)) {
        return rv;
      }
      moduleInfo.slots().AppendElement(std::move(slotInfo));
    }
  }

  return NS_OK;
}

NS_IMPL_ISUPPORTS(RemotePKCS11Module, nsIPKCS11Module, nsIPKCS11Module153)

RemotePKCS11Module::RemotePKCS11Module(const ModuleInfo& moduleInfo)
    : mModuleInfo(moduleInfo) {}

NS_IMETHODIMP
RemotePKCS11Module::GetName(/*out*/ nsACString& name) {
  name.Assign(mModuleInfo.name());
  return NS_OK;
}

NS_IMETHODIMP
RemotePKCS11Module::GetLibName(/*out*/ nsACString& libName) {
  libName.Assign(mModuleInfo.libName());
  return NS_OK;
}

NS_IMETHODIMP
RemotePKCS11Module::GetSlots(nsTArray<RefPtr<nsIPKCS11Slot153>>& slots) {
  slots.Clear();
  for (auto& slot : mModuleInfo.slots()) {
    slots.AppendElement(new RemotePKCS11Slot(slot));
  }
  return NS_OK;
}

NS_IMETHODIMP
RemotePKCS11Module::FindSlotByName(const nsACString& name,
                                   /*out*/ nsIPKCS11Slot** _retval) {
  NS_ENSURE_ARG_POINTER(_retval);
  for (auto& slot : mModuleInfo.slots()) {
    if (slot.name().Equals(name) || slot.tokenName().Equals(name)) {
      nsCOMPtr<nsIPKCS11Slot> result = new RemotePKCS11Slot(slot);
      result.forget(_retval);
      return NS_OK;
    }
  }
  return NS_ERROR_FAILURE;
}

NS_IMETHODIMP
RemotePKCS11Module::ListSlots(nsISimpleEnumerator** _retval) {
  NS_ENSURE_ARG_POINTER(_retval);
  nsCOMArray<nsIPKCS11Slot> array;
  for (auto& slot : mModuleInfo.slots()) {
    array.AppendObject(new RemotePKCS11Slot(slot));
  }
  return NS_NewArrayEnumerator(_retval, array, NS_GET_IID(nsIPKCS11Slot));
}
#endif  // NIGHTLY_BUILD && !MOZ_NO_SMART_CARDS
