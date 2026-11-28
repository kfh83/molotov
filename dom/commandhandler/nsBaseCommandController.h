/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef nsBaseCommandController_h_
#define nsBaseCommandController_h_

#include "nsIController.h"
#include "nsIControllerContext.h"
#include "nsIInterfaceRequestor.h"
#include "nsIWeakReferenceUtils.h"

#define NS_BASECOMMANDCONTROLLER_IID \
  {0xd749fad0, 0xccf1, 0x4972, {0xb9, 0xa3, 0xd4, 0x1b, 0xaf, 0xee, 0xf1, 0xb7}}

class nsControllerCommandTable;

// The base editor controller is used for both text widgets, and all other text
// and html editing
class nsBaseCommandController final : public nsIController,
                                      public nsICommandController,
                                      public nsICommandController153,
                                      public nsIControllerContext,
                                      public nsIInterfaceRequestor {
 public:
  // For the 52 contract; nsIControllerContext::Init supplies the table.
  nsBaseCommandController() = default;
  explicit nsBaseCommandController(nsControllerCommandTable*);
  void SetContext(nsISupportsWeakReference* aContext) {
    mContext = do_GetWeakReference(aContext);
    mRawContext = nullptr;
  }

  NS_DECL_ISUPPORTS
  NS_DECL_NSICONTROLLER
  NS_DECL_NSICOMMANDCONTROLLER153
  NS_DECL_NSICONTROLLERCONTEXT
  NS_DECL_NSIINTERFACEREQUESTOR
  // nsICommandController (52): getSupportedCommands as an out-array; the
  // other members share the 153 signature.
  NS_IMETHOD GetSupportedCommands(uint32_t* aCount,
                                  char*** aCommands) override;
  NS_INLINE_DECL_STATIC_IID(NS_BASECOMMANDCONTROLLER_IID)

  static already_AddRefed<nsBaseCommandController> CreateWindowController();
  static already_AddRefed<nsBaseCommandController> CreateEditorController();
  static already_AddRefed<nsBaseCommandController> CreateEditingController();
  static already_AddRefed<nsBaseCommandController> CreateHTMLEditorController();
  static already_AddRefed<nsBaseCommandController>
  CreateHTMLEditorDocStateController();

 protected:
  virtual ~nsBaseCommandController();

 private:
  already_AddRefed<nsISupports> GetCommandContext() const;

  nsWeakPtr mContext;
  // Contexts without weak reference support, unowned as in 52.
  nsISupports* mRawContext = nullptr;

  // Our reference to the command manager
  RefPtr<nsControllerCommandTable> mCommandTable;
};

inline nsISupports* ToSupports(nsBaseCommandController* aController) {
  return static_cast<nsIController*>(aController);
}

#endif /* nsBaseCommandController_h_ */
