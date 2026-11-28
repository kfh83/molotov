/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

"use strict";

// Error codes restored from Firefox 52. Components.results only exposes the
// names listed in js/xpconnect/src/xpc.msg, so the sample covers the restored
// codes that 52 exposed there (XPCONNECT and NETWORK modules).

const MODULE_BASE_OFFSET = 0x45;
const MODULE_NETWORK = 6;
const MODULE_XPCONNECT = 18;

function FAILURE(module, code) {
  return ((1 << 31) | ((module + MODULE_BASE_OFFSET) << 16) | code) >>> 0;
}

add_task(function test_restored_codes() {
  const expected = {
    NS_ERROR_XPC_CANT_GET_JSOBJECT_OF_DOM_OBJECT: FAILURE(MODULE_XPCONNECT, 42),
    NS_ERROR_XPC_CANT_PASS_CPOW_TO_NATIVE: FAILURE(MODULE_XPCONNECT, 54),
    NS_ERROR_FTP_LOGIN: FAILURE(MODULE_NETWORK, 21),
    NS_ERROR_FTP_CWD: FAILURE(MODULE_NETWORK, 22),
    NS_ERROR_FTP_PASV: FAILURE(MODULE_NETWORK, 23),
    NS_ERROR_FTP_PWD: FAILURE(MODULE_NETWORK, 24),
    NS_ERROR_FTP_LIST: FAILURE(MODULE_NETWORK, 28),
    NS_ERROR_REMOTE_XUL: FAILURE(MODULE_NETWORK, 75),
  };
  for (const [name, value] of Object.entries(expected)) {
    Assert.equal(Cr[name], value, `Cr.${name} has its 52 value`);
  }
});

add_task(function test_clashing_codes_absent() {
  // 52 names whose values 153 reuses for other codes in the same module.
  const clashing = [
    "NS_ERROR_DOM_JS_EXCEPTION",
    "NS_ERROR_DOM_DOMEXCEPTION",
    "NS_ERROR_DOM_EXCEPTION_ON_JSCONTEXT",
    "NS_ERROR_DOM_INVALID_STATE_XHR_HAS_WRONG_RESPONSETYPE_FOR_RESPONSETEXT",
    "NS_ERROR_DOM_INVALID_STATE_XHR_CHUNKED_RESPONSETYPES_UNSUPPORTED_FOR_SYNC",
    "NS_ERROR_DOM_INVALID_ACCESS_XHR_TIMEOUT_AND_RESPONSETYPE_UNSUPPORTED_FOR_SYNC",
    "NS_ERROR_SRI_DISABLED",
  ];
  for (const name of clashing) {
    Assert.equal(Cr[name], undefined, `Cr.${name} is not defined`);
  }
});
