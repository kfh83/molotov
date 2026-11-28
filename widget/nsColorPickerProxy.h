/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef nsColorPickerProxy_h
#define nsColorPickerProxy_h

#include "nsIColorPicker.h"

#include "mozilla/dom/PColorPickerChild.h"

class nsColorPickerProxy final : public nsIColorPicker,
                                 public nsIColorPicker153,
                                 public mozilla::dom::PColorPickerChild {
 public:
  NS_DECL_ISUPPORTS
  NS_DECL_NSICOLORPICKER153

  // nsIColorPicker
  NS_IMETHOD Init(mozIDOMWindowProxy* aParent, const nsAString& aTitle,
                  const nsAString& aInitialColor) override;

  nsColorPickerProxy() = default;

  virtual mozilla::ipc::IPCResult RecvUpdate(const nsAString& aColor) override;
  virtual mozilla::ipc::IPCResult Recv__delete__(
      const nsAString& aColor) override;
  virtual void ActorDestroy(ActorDestroyReason aWhy) override;

 private:
  ~nsColorPickerProxy() = default;

  nsCOMPtr<nsIColorPickerShownCallback> mCallback;
  nsString mTitle;
  nsString mInitialColor;
};

#endif  // nsColorPickerProxy_h
