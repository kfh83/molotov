/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "nsBaseCommandController.h"

#include "mozilla/ControllerCommand.h"
#include "nsControllerCommandTable.h"
#include "nsIWeakReferenceUtils.h"
#include "nsQueryObject.h"
#include "nsString.h"

NS_IMPL_ISUPPORTS(nsBaseCommandController, nsIController, nsICommandController,
                  nsICommandController153, nsIControllerContext,
                  nsIInterfaceRequestor, nsBaseCommandController);

nsBaseCommandController::nsBaseCommandController(
    nsControllerCommandTable* aControllerCommandTable)
    : mCommandTable(aControllerCommandTable) {}

nsBaseCommandController::~nsBaseCommandController() = default;

already_AddRefed<nsISupports> nsBaseCommandController::GetCommandContext()
    const {
  if (mRawContext) {
    return do_AddRef(mRawContext);
  }
  nsCOMPtr<nsISupports> context = do_QueryReferent(mContext);
  return context.forget();
}

/* =======================================================================
 * nsIControllerContext
 * ======================================================================= */

NS_IMETHODIMP
nsBaseCommandController::Init(nsIControllerCommandTable* aCommandTable) {
  if (!aCommandTable) {
    mCommandTable = new nsControllerCommandTable();
    return NS_OK;
  }
  RefPtr<nsControllerCommandTable> table = do_QueryObject(aCommandTable);
  // The table must be the engine's; script tables are not supported.
  NS_ENSURE_TRUE(table, NS_ERROR_INVALID_ARG);
  mCommandTable = std::move(table);
  return NS_OK;
}

NS_IMETHODIMP
nsBaseCommandController::SetCommandContext(nsISupports* aCommandContext) {
  mContext = nullptr;
  mRawContext = nullptr;
  if (!aCommandContext) {
    return NS_OK;
  }
  nsCOMPtr<nsISupportsWeakReference> weak = do_QueryInterface(aCommandContext);
  if (weak) {
    return weak->GetWeakReference(getter_AddRefs(mContext));
  }
  mRawContext = aCommandContext;
  return NS_OK;
}

/* =======================================================================
 * nsIInterfaceRequestor
 * ======================================================================= */

NS_IMETHODIMP
nsBaseCommandController::GetInterface(const nsIID& aIID, void** aResult) {
  NS_ENSURE_ARG_POINTER(aResult);
  if (NS_SUCCEEDED(QueryInterface(aIID, aResult))) {
    return NS_OK;
  }
  if (aIID.Equals(NS_GET_IID(nsIControllerCommandTable))) {
    if (mCommandTable) {
      return mCommandTable->QueryInterface(aIID, aResult);
    }
    return NS_ERROR_NOT_INITIALIZED;
  }
  return NS_NOINTERFACE;
}

/* =======================================================================
 * nsIController
 * ======================================================================= */

NS_IMETHODIMP
nsBaseCommandController::IsCommandEnabled(const char* aCommand, bool* aResult) {
  NS_ENSURE_ARG_POINTER(aCommand);
  NS_ENSURE_ARG_POINTER(aResult);
  NS_ENSURE_STATE(mCommandTable);
  nsCOMPtr<nsISupports> context = GetCommandContext();
  *aResult =
      mCommandTable->IsCommandEnabled(nsDependentCString(aCommand), context);
  return NS_OK;
}

NS_IMETHODIMP
nsBaseCommandController::SupportsCommand(const char* aCommand, bool* aResult) {
  NS_ENSURE_ARG_POINTER(aCommand);
  NS_ENSURE_ARG_POINTER(aResult);
  NS_ENSURE_STATE(mCommandTable);
  *aResult = mCommandTable->SupportsCommand(nsDependentCString(aCommand));
  return NS_OK;
}

NS_IMETHODIMP
nsBaseCommandController::DoCommand(const char* aCommand) {
  NS_ENSURE_ARG_POINTER(aCommand);
  NS_ENSURE_STATE(mCommandTable);

  nsCOMPtr<nsISupports> context = GetCommandContext();
  RefPtr<nsControllerCommandTable> table = mCommandTable;
  nsDependentCString command(aCommand);
  if (RefPtr handler = table->FindCommandHandler(command)) {
    return handler->DoCommand(command, nullptr, context);
  }
  return NS_OK;
}

NS_IMETHODIMP
nsBaseCommandController::DoCommandWithParams(const char* aCommand,
                                             nsICommandParams* aParams) {
  NS_ENSURE_ARG_POINTER(aCommand);
  NS_ENSURE_STATE(mCommandTable);

  nsCOMPtr<nsISupports> context = GetCommandContext();
  RefPtr<nsControllerCommandTable> table = mCommandTable;
  nsDependentCString command(aCommand);
  if (RefPtr handler = table->FindCommandHandler(command)) {
    handler->DoCommand(command, aParams, context);
  }
  return NS_OK;
}

NS_IMETHODIMP
nsBaseCommandController::GetCommandStateWithParams(const char* aCommand,
                                                   nsICommandParams* aParams) {
  NS_ENSURE_ARG_POINTER(aCommand);
  NS_ENSURE_STATE(mCommandTable);

  nsCOMPtr<nsISupports> context = GetCommandContext();
  nsDependentCString command(aCommand);
  if (RefPtr handler = mCommandTable->FindCommandHandler(command)) {
    handler->GetCommandStateParams(command, aParams, context);
  }
  return NS_OK;
}

NS_IMETHODIMP
nsBaseCommandController::OnEvent(const char* aEventName) {
  NS_ENSURE_ARG_POINTER(aEventName);
  return NS_OK;
}

NS_IMETHODIMP
nsBaseCommandController::GetSupportedCommands(nsTArray<nsCString>& aCommands) {
  NS_ENSURE_STATE(mCommandTable);
  mCommandTable->GetSupportedCommands(aCommands);
  return NS_OK;
}

NS_IMETHODIMP
nsBaseCommandController::GetSupportedCommands(uint32_t* aCount,
                                              char*** aCommands) {
  NS_ENSURE_STATE(mCommandTable);
  nsTArray<nsCString> commands;
  mCommandTable->GetSupportedCommands(commands);
  char** result =
      static_cast<char**>(moz_xmalloc(sizeof(char*) * commands.Length()));
  for (uint32_t i = 0; i < commands.Length(); ++i) {
    result[i] = ToNewCString(commands[i]);
  }
  *aCount = commands.Length();
  *aCommands = result;
  return NS_OK;
}

already_AddRefed<nsBaseCommandController>
nsBaseCommandController::CreateWindowController() {
  return mozilla::MakeAndAddRef<nsBaseCommandController>(
      nsControllerCommandTable::WindowCommandTable());
}

already_AddRefed<nsBaseCommandController>
nsBaseCommandController::CreateEditorController() {
  return mozilla::MakeAndAddRef<nsBaseCommandController>(
      nsControllerCommandTable::EditorCommandTable());
}

already_AddRefed<nsBaseCommandController>
nsBaseCommandController::CreateEditingController() {
  return mozilla::MakeAndAddRef<nsBaseCommandController>(
      nsControllerCommandTable::EditingCommandTable());
}

already_AddRefed<nsBaseCommandController>
nsBaseCommandController::CreateHTMLEditorController() {
  return mozilla::MakeAndAddRef<nsBaseCommandController>(
      nsControllerCommandTable::HTMLEditorCommandTable());
}

already_AddRefed<nsBaseCommandController>
nsBaseCommandController::CreateHTMLEditorDocStateController() {
  return mozilla::MakeAndAddRef<nsBaseCommandController>(
      nsControllerCommandTable::HTMLEditorDocStateCommandTable());
}
