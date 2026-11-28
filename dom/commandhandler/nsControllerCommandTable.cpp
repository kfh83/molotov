/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "nsControllerCommandTable.h"

#include "mozilla/ClearOnShutdown.h"
#include "mozilla/ControllerCommand.h"
#include "mozilla/EditorController.h"
#include "mozilla/HTMLEditorController.h"
#include "nsGlobalWindowCommands.h"
#include "nsIControllerCommand.h"
#include "nsString.h"

using mozilla::ControllerCommand;

// this value is used to size the hash table. Just a sensible upper bound
#define NUM_COMMANDS_LENGTH 32

nsControllerCommandTable::nsControllerCommandTable()
    : mCommandsTable(NUM_COMMANDS_LENGTH) {}

nsControllerCommandTable::~nsControllerCommandTable() = default;

NS_IMPL_ISUPPORTS(nsControllerCommandTable, nsIControllerCommandTable,
                  nsISupportsWeakReference, nsControllerCommandTable)

namespace {

// A script/XPCOM nsIControllerCommand registered in the table.
class XPCOMControllerCommand final : public ControllerCommand {
 public:
  explicit XPCOMControllerCommand(nsIControllerCommand* aCommand)
      : mCommand(aCommand) {}

  DECL_CONTROLLER_COMMAND

  nsIControllerCommand* AsXPCOMCommand() override { return mCommand; }

 private:
  ~XPCOMControllerCommand() = default;

  const nsCOMPtr<nsIControllerCommand> mCommand;
};

bool XPCOMControllerCommand::IsCommandEnabled(const nsACString& aCommandName,
                                              nsISupports* aCommandContext) {
  bool enabled = false;
  nsresult rv = mCommand->IsCommandEnabled(
      PromiseFlatCString(aCommandName).get(), aCommandContext, &enabled);
  return NS_SUCCEEDED(rv) && enabled;
}

void XPCOMControllerCommand::GetCommandStateParams(
    const nsACString& aCommandName, nsICommandParams* aParams,
    nsISupports* aCommandContext) {
  mCommand->GetCommandStateParams(PromiseFlatCString(aCommandName).get(),
                                  aParams, aCommandContext);
}

nsresult XPCOMControllerCommand::DoCommand(const nsACString& aCommandName,
                                           nsICommandParams* aParams,
                                           nsISupports* aCommandContext) {
  nsCOMPtr<nsIControllerCommand> command = mCommand;
  const nsPromiseFlatCString& name = PromiseFlatCString(aCommandName);
  if (aParams) {
    return command->DoCommandParams(name.get(), aParams, aCommandContext);
  }
  return command->DoCommand(name.get(), aCommandContext);
}

// A native command handed out by findCommandHandler.
class NativeControllerCommand final : public nsIControllerCommand {
 public:
  explicit NativeControllerCommand(ControllerCommand* aCommand)
      : mCommand(aCommand) {}

  NS_DECL_ISUPPORTS
  NS_DECL_NSICONTROLLERCOMMAND

 private:
  ~NativeControllerCommand() = default;

  const RefPtr<ControllerCommand> mCommand;
};

NS_IMPL_ISUPPORTS(NativeControllerCommand, nsIControllerCommand)

NS_IMETHODIMP
NativeControllerCommand::IsCommandEnabled(const char* aCommandName,
                                          nsISupports* aCommandContext,
                                          bool* aResult) {
  NS_ENSURE_ARG_POINTER(aCommandName);
  NS_ENSURE_ARG_POINTER(aResult);
  *aResult = mCommand->IsCommandEnabled(nsDependentCString(aCommandName),
                                        aCommandContext);
  return NS_OK;
}

NS_IMETHODIMP
NativeControllerCommand::GetCommandStateParams(const char* aCommandName,
                                               nsICommandParams* aParams,
                                               nsISupports* aCommandContext) {
  NS_ENSURE_ARG_POINTER(aCommandName);
  mCommand->GetCommandStateParams(nsDependentCString(aCommandName), aParams,
                                  aCommandContext);
  return NS_OK;
}

MOZ_CAN_RUN_SCRIPT_BOUNDARY NS_IMETHODIMP NativeControllerCommand::DoCommand(
    const char* aCommandName, nsISupports* aCommandContext) {
  NS_ENSURE_ARG_POINTER(aCommandName);
  RefPtr<ControllerCommand> command = mCommand;
  nsCOMPtr<nsISupports> context = aCommandContext;
  return command->DoCommand(nsDependentCString(aCommandName), nullptr,
                            context);
}

MOZ_CAN_RUN_SCRIPT_BOUNDARY NS_IMETHODIMP
NativeControllerCommand::DoCommandParams(const char* aCommandName,
                                         nsICommandParams* aParams,
                                         nsISupports* aCommandContext) {
  NS_ENSURE_ARG_POINTER(aCommandName);
  RefPtr<ControllerCommand> command = mCommand;
  nsCOMPtr<nsICommandParams> params = aParams;
  nsCOMPtr<nsISupports> context = aCommandContext;
  return command->DoCommand(nsDependentCString(aCommandName), params, context);
}

}  // namespace

void nsControllerCommandTable::RegisterCommand(const nsACString& aName,
                                               ControllerCommand* aCommand) {
  MOZ_DIAGNOSTIC_ASSERT(mMutable);
  mCommandsTable.InsertOrUpdate(aName, aCommand);
}

void nsControllerCommandTable::UnregisterCommand(const nsACString& aCommandName,
                                                 ControllerCommand* aCommand) {
  MOZ_DIAGNOSTIC_ASSERT(mMutable);
  mCommandsTable.Remove(aCommandName);
}

ControllerCommand* nsControllerCommandTable::FindCommandHandler(
    const nsACString& aCommandName) const {
  return mCommandsTable.GetWeak(aCommandName);
}

bool nsControllerCommandTable::IsCommandEnabled(const nsACString& aCommandName,
                                                nsISupports* aContext) const {
  RefPtr handler = FindCommandHandler(aCommandName);
  if (!handler) {
    NS_WARNING(
        "Controller command table asked about a command that it does "
        "not handle");
    return false;
  }
  return handler->IsCommandEnabled(aCommandName, aContext);
}

void nsControllerCommandTable::GetSupportedCommands(
    nsTArray<nsCString>& aCommands) const {
  mozilla::AppendToArray(aCommands, mCommandsTable.Keys());
}

NS_IMETHODIMP
nsControllerCommandTable::MakeImmutable() {
  mMutable = false;
  return NS_OK;
}

NS_IMETHODIMP
nsControllerCommandTable::RegisterCommand(const char* aCommandName,
                                          nsIControllerCommand* aCommand) {
  NS_ENSURE_ARG_POINTER(aCommandName);
  NS_ENSURE_ARG_POINTER(aCommand);
  NS_ENSURE_TRUE(mMutable, NS_ERROR_FAILURE);
  RefPtr<ControllerCommand> command = new XPCOMControllerCommand(aCommand);
  RegisterCommand(nsDependentCString(aCommandName), command);
  return NS_OK;
}

NS_IMETHODIMP
nsControllerCommandTable::UnregisterCommand(const char* aCommandName,
                                            nsIControllerCommand* aCommand) {
  NS_ENSURE_ARG_POINTER(aCommandName);
  NS_ENSURE_TRUE(mMutable, NS_ERROR_FAILURE);
  nsDependentCString name(aCommandName);
  if (!mCommandsTable.Contains(name)) {
    return NS_ERROR_FAILURE;
  }
  mCommandsTable.Remove(name);
  return NS_OK;
}

NS_IMETHODIMP
nsControllerCommandTable::FindCommandHandler(const char* aCommandName,
                                             nsIControllerCommand** aResult) {
  NS_ENSURE_ARG_POINTER(aCommandName);
  NS_ENSURE_ARG_POINTER(aResult);
  *aResult = nullptr;
  ControllerCommand* handler =
      FindCommandHandler(nsDependentCString(aCommandName));
  if (!handler) {
    return NS_ERROR_FAILURE;
  }
  nsCOMPtr<nsIControllerCommand> command = handler->AsXPCOMCommand();
  if (!command) {
    command = new NativeControllerCommand(handler);
  }
  command.forget(aResult);
  return NS_OK;
}

NS_IMETHODIMP
nsControllerCommandTable::IsCommandEnabled(const char* aCommandName,
                                           nsISupports* aCommandRefCon,
                                           bool* aResult) {
  NS_ENSURE_ARG_POINTER(aCommandName);
  NS_ENSURE_ARG_POINTER(aResult);
  *aResult = IsCommandEnabled(nsDependentCString(aCommandName), aCommandRefCon);
  return NS_OK;
}

NS_IMETHODIMP
nsControllerCommandTable::UpdateCommandState(const char* aCommandName,
                                             nsISupports* aCommandRefCon) {
  NS_ENSURE_ARG_POINTER(aCommandName);
  if (!FindCommandHandler(nsDependentCString(aCommandName))) {
    NS_WARNING(
        "Controller command table asked to update the state of a "
        "command that it does not handle");
    return NS_OK;
  }
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP
nsControllerCommandTable::SupportsCommand(const char* aCommandName,
                                          nsISupports* aCommandRefCon,
                                          bool* aResult) {
  NS_ENSURE_ARG_POINTER(aCommandName);
  NS_ENSURE_ARG_POINTER(aResult);
  *aResult = SupportsCommand(nsDependentCString(aCommandName));
  return NS_OK;
}

MOZ_CAN_RUN_SCRIPT_BOUNDARY NS_IMETHODIMP nsControllerCommandTable::DoCommand(
    const char* aCommandName, nsISupports* aCommandRefCon) {
  return DoCommandParams(aCommandName, nullptr, aCommandRefCon);
}

MOZ_CAN_RUN_SCRIPT_BOUNDARY NS_IMETHODIMP
nsControllerCommandTable::DoCommandParams(const char* aCommandName,
                                          nsICommandParams* aParam,
                                          nsISupports* aCommandRefCon) {
  NS_ENSURE_ARG_POINTER(aCommandName);
  nsDependentCString name(aCommandName);
  RefPtr<ControllerCommand> handler = FindCommandHandler(name);
  if (!handler) {
    NS_WARNING(
        "Controller command table asked to do a command that it does "
        "not handle");
    return NS_OK;
  }
  nsCOMPtr<nsICommandParams> params = aParam;
  nsCOMPtr<nsISupports> context = aCommandRefCon;
  return handler->DoCommand(name, params, context);
}

NS_IMETHODIMP
nsControllerCommandTable::GetCommandState(const char* aCommandName,
                                          nsICommandParams* aParam,
                                          nsISupports* aCommandRefCon) {
  NS_ENSURE_ARG_POINTER(aCommandName);
  nsDependentCString name(aCommandName);
  RefPtr<ControllerCommand> handler = FindCommandHandler(name);
  if (!handler) {
    NS_WARNING(
        "Controller command table asked to do a command that it does "
        "not handle");
    return NS_OK;
  }
  handler->GetCommandStateParams(name, aParam, aCommandRefCon);
  return NS_OK;
}

NS_IMETHODIMP
nsControllerCommandTable::GetSupportedCommands(uint32_t* aCount,
                                               char*** aCommands) {
  nsTArray<nsCString> commands;
  GetSupportedCommands(commands);
  char** result =
      static_cast<char**>(moz_xmalloc(sizeof(char*) * commands.Length()));
  for (uint32_t i = 0; i < commands.Length(); ++i) {
    result[i] = ToNewCString(commands[i]);
  }
  *aCount = commands.Length();
  *aCommands = result;
  return NS_OK;
}

using CommandTableRegistrar = void (*)(nsControllerCommandTable*);

static nsControllerCommandTable* EnsureCommandTableWithCommands(
    mozilla::StaticRefPtr<nsControllerCommandTable>& aTable,
    CommandTableRegistrar aRegistrar) {
  if (!aTable) {
    aTable = new nsControllerCommandTable();
    aRegistrar(aTable);
    aTable->MakeImmutable();
    ClearOnShutdown(&aTable);
  }
  return aTable;
}

// static
nsControllerCommandTable* nsControllerCommandTable::EditorCommandTable() {
  static mozilla::StaticRefPtr<nsControllerCommandTable> sTable;
  return EnsureCommandTableWithCommands(
      sTable, mozilla::EditorController::RegisterEditorCommands);
}

// static
nsControllerCommandTable* nsControllerCommandTable::EditingCommandTable() {
  static mozilla::StaticRefPtr<nsControllerCommandTable> sTable;
  return EnsureCommandTableWithCommands(
      sTable, mozilla::EditorController::RegisterEditingCommands);
}

// static
nsControllerCommandTable* nsControllerCommandTable::HTMLEditorCommandTable() {
  static mozilla::StaticRefPtr<nsControllerCommandTable> sTable;
  return EnsureCommandTableWithCommands(
      sTable, mozilla::HTMLEditorController::RegisterHTMLEditorCommands);
}

// static
nsControllerCommandTable*
nsControllerCommandTable::HTMLEditorDocStateCommandTable() {
  static mozilla::StaticRefPtr<nsControllerCommandTable> sTable;
  return EnsureCommandTableWithCommands(
      sTable, mozilla::HTMLEditorController::RegisterEditorDocStateCommands);
}

// static
nsControllerCommandTable* nsControllerCommandTable::WindowCommandTable() {
  static mozilla::StaticRefPtr<nsControllerCommandTable> sTable;
  return EnsureCommandTableWithCommands(
      sTable, nsWindowCommandRegistration::RegisterWindowCommands);
}
