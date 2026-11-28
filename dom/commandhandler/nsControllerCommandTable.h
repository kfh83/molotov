/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef nsControllerCommandTable_h_
#define nsControllerCommandTable_h_

#include "nsHashKeys.h"
#include "nsIControllerCommandTable.h"
#include "nsISupportsImpl.h"
#include "nsRefPtrHashtable.h"
#include "nsWeakReference.h"

#define NS_CONTROLLERCOMMANDTABLE_IID \
  {0x5f67579e, 0x0edd, 0x4898, {0x84, 0x13, 0xbc, 0x5b, 0xe8, 0x4a, 0xea, 0xa5}}

namespace mozilla {
class ControllerCommand;
}

class nsICommandParams;

class nsControllerCommandTable final : public nsIControllerCommandTable,
                                       public nsSupportsWeakReference {
 public:
  nsControllerCommandTable();

  NS_DECL_ISUPPORTS
  NS_DECL_NSICONTROLLERCOMMANDTABLE
  NS_INLINE_DECL_STATIC_IID(NS_CONTROLLERCOMMANDTABLE_IID)

  static nsControllerCommandTable* EditorCommandTable();
  static nsControllerCommandTable* EditingCommandTable();
  static nsControllerCommandTable* HTMLEditorCommandTable();
  static nsControllerCommandTable* HTMLEditorDocStateCommandTable();
  static nsControllerCommandTable* WindowCommandTable();

  void RegisterCommand(const nsACString&, mozilla::ControllerCommand*);
  void UnregisterCommand(const nsACString&, mozilla::ControllerCommand*);
  mozilla::ControllerCommand* FindCommandHandler(const nsACString&) const;
  bool IsCommandEnabled(const nsACString&, nsISupports* aContext) const;
  bool SupportsCommand(const nsACString& aName) const {
    return !!FindCommandHandler(aName);
  }
  void GetSupportedCommands(nsTArray<nsCString>&) const;

 private:
  ~nsControllerCommandTable();
  // Hash table of nsIControllerCommands, keyed by command name.
  nsRefPtrHashtable<nsCStringHashKey, mozilla::ControllerCommand>
      mCommandsTable;

  // Are we mutable?
  bool mMutable = true;
};

#endif  // nsControllerCommandTable_h_
