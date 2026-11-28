/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

// nsIHandlerService is declared as in Firefox 52; the later declaration lives
// on nsIHandlerService153, which the handler service implements as well.

"use strict";

const { MockRegistrar } = ChromeUtils.importESModule(
  "resource://testing-common/MockRegistrar.sys.mjs"
);

const TEST_SCHEME = "molotovhandler52";

add_task(function test_iids() {
  Assert.equal(
    Ci.nsIHandlerService.number,
    "{53f0ad17-ec62-46a1-adbc-efccc06babcd}"
  );
  Assert.ok(Ci.nsIHandlerService153);
  Assert.notEqual(Ci.nsIHandlerService153.number, Ci.nsIHandlerService.number);
});

add_task(async function test_service_implements_both() {
  let svc = Cc["@mozilla.org/uriloader/handler-service;1"].getService(
    Ci.nsIHandlerService
  );
  let svc153 = svc.QueryInterface(Ci.nsIHandlerService153);
  Assert.equal(svc.QueryInterface(Ci.nsIHandlerService), svc);
  svc153.asyncInit();

  let info = Cc["@mozilla.org/uriloader/external-protocol-service;1"]
    .getService(Ci.nsIExternalProtocolService)
    .getProtocolHandlerInfo(TEST_SCHEME);
  Assert.ok(!svc.exists(info));
  info.alwaysAskBeforeHandling = false;
  info.preferredAction = Ci.nsIHandlerInfo.useSystemDefault;
  svc.store(info);
  Assert.ok(svc153.exists(info));
  let types = [];
  let handlers = svc.enumerate();
  while (handlers.hasMoreElements()) {
    types.push(handlers.getNext().QueryInterface(Ci.nsIHandlerInfo).type);
  }
  Assert.ok(types.includes(TEST_SCHEME));
  svc.remove(info);
  Assert.ok(!svc.exists(info));
});

add_task(function test_native_calls_52_service() {
  // A handler service written for 52 only implements nsIHandlerService;
  // native code reaches its members through the 52 interface.
  let calls = [];
  let cid = MockRegistrar.register("@mozilla.org/uriloader/handler-service;1", {
    QueryInterface: ChromeUtils.generateQI(["nsIHandlerService"]),
    exists(aHandlerInfo) {
      calls.push(["exists", aHandlerInfo.type]);
      return true;
    },
    fillHandlerInfo(aHandlerInfo, aOverrideType) {
      calls.push(["fillHandlerInfo", aHandlerInfo.type, aOverrideType]);
      aHandlerInfo.alwaysAskBeforeHandling = false;
    },
  });
  try {
    let info = Cc["@mozilla.org/uriloader/external-protocol-service;1"]
      .getService(Ci.nsIExternalProtocolService)
      .getProtocolHandlerInfo(TEST_SCHEME);
    Assert.ok(!info.alwaysAskBeforeHandling);
  } finally {
    MockRegistrar.unregister(cid);
  }
  Assert.deepEqual(calls, [
    ["exists", TEST_SCHEME],
    ["fillHandlerInfo", TEST_SCHEME, ""],
  ]);
});
