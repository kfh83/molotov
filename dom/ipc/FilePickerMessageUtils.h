/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef mozilla_dom_filepicker_message_utils_h_
#define mozilla_dom_filepicker_message_utils_h_

#include "ipc/EnumSerializer.h"
#include "nsIFilePicker.h"

namespace IPC {
template <>
struct ParamTraits<nsIFilePicker153::Mode>
    : public ContiguousEnumSerializerInclusive<
          nsIFilePicker153::Mode, nsIFilePicker153::Mode::modeOpen,
          nsIFilePicker153::Mode::modeOpenMultiple> {};

template <>
struct ParamTraits<nsIFilePicker153::CaptureTarget>
    : public ContiguousEnumSerializerInclusive<
          nsIFilePicker153::CaptureTarget,
          nsIFilePicker153::CaptureTarget::captureNone,
          nsIFilePicker153::CaptureTarget::captureEnv> {};

template <>
struct ParamTraits<nsIFilePicker153::ResultCode>
    : public ContiguousEnumSerializerInclusive<
          nsIFilePicker153::ResultCode, nsIFilePicker153::ResultCode::returnOK,
          nsIFilePicker153::ResultCode::returnReplace> {};
}  // namespace IPC

#endif  // mozilla_dom_filepicker_message_utils_h_
