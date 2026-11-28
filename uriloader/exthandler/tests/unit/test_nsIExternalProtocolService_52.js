/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

// nsIExternalProtocolService and nsIContentDispatchChooser are declared as in
// Firefox 52; the later declarations live on the 153 twins, which the same
// objects implement.

"use strict";

const { MockRegistrar } = ChromeUtils.importESModule(
  "resource://testing-common/MockRegistrar.sys.mjs"
);

const TEST_SCHEME = "molotovproto52";
const CHOOSER_CONTRACT = "@mozilla.org/content-dispatch-chooser;1";

add_setup(function () {
  do_get_profile();
  // Allow loads of the test scheme through the external protocol service.
  Services.prefs.setBoolPref(
    "network.protocol-handler.external." + TEST_SCHEME,
    true
  );
  registerCleanupFunction(() => {
    Services.prefs.clearUserPref(
      "network.protocol-handler.external." + TEST_SCHEME
    );
  });
});

add_task(function test_iids() {
  Assert.equal(
    Ci.nsIExternalProtocolService.number,
    "{70f93b7a-3ec6-4bcb-b093-92d9984c9f83}"
  );
  Assert.equal(
    Ci.nsIContentDispatchChooser.number,
    "{456ca3b2-02be-4f97-89a2-08c08d3ad88f}"
  );
  for (let name of ["nsIExternalProtocolService", "nsIContentDispatchChooser"]) {
    Assert.ok(Ci[name + "153"], `${name}153 exists`);
    Assert.notEqual(Ci[name + "153"].number, Ci[name].number);
  }
  Assert.equal(Ci.nsIContentDispatchChooser.REASON_CANNOT_HANDLE, 0);
});

function uri(path) {
  return Services.io.newURI(`${TEST_SCHEME}:${path}`);
}

add_task(function test_service_and_52_chooser() {
  // The first wrapper of the service only knows the 52 interface.
  let svc = Cc["@mozilla.org/uriloader/external-protocol-service;1"].getService(
    Ci.nsIExternalProtocolService
  );
  for (let member of [
    "externalProtocolHandlerExists",
    "isExposedProtocol",
    "getProtocolHandlerInfo",
    "getProtocolHandlerInfoFromOS",
    "setProtocolHandlerDefaults",
    "loadUrl",
    "loadURI",
    "getApplicationDescription",
  ]) {
    Assert.ok(member in svc, `nsIExternalProtocolService has ${member}`);
  }
  for (let member of ["loadURI153", "isCurrentAppOSDefaultForProtocol"]) {
    Assert.ok(!(member in svc), `nsIExternalProtocolService lacks ${member}`);
  }
  Assert.ok(!svc.externalProtocolHandlerExists(TEST_SCHEME));

  // A chooser written for 52 only asks; native code reaches it through the
  // 52 interface with the window context and the reason.
  let asked = [];
  let cid = MockRegistrar.register(CHOOSER_CONTRACT, {
    QueryInterface: ChromeUtils.generateQI(["nsIContentDispatchChooser"]),
    ask(aHandler, aWindowContext, aURI, aReason) {
      asked.push([aHandler.type, aWindowContext, aURI.spec, aReason]);
    },
  });
  try {
    svc.loadURI(uri("one"));
    svc.loadUrl(uri("two"));
  } finally {
    MockRegistrar.unregister(cid);
  }
  Assert.deepEqual(asked, [
    [TEST_SCHEME, null, uri("one").spec, 0],
    [TEST_SCHEME, null, uri("two").spec, 0],
  ]);
});

add_task(function test_service_153() {
  let svc = Cc["@mozilla.org/uriloader/external-protocol-service;1"].getService(
    Ci.nsIExternalProtocolService153
  );
  Assert.ok("loadURI153" in svc);
  Assert.ok("isCurrentAppOSDefaultForProtocol" in svc);

  let handled = [];
  let cid = MockRegistrar.register(CHOOSER_CONTRACT, {
    QueryInterface: ChromeUtils.generateQI(["nsIContentDispatchChooser153"]),
    handleURI(aHandler, aURI, aPrincipal, aBrowsingContext) {
      handled.push([aHandler.type, aURI.spec, aPrincipal, aBrowsingContext]);
    },
  });
  try {
    svc.loadURI153(
      uri("three"),
      Services.scriptSecurityManager.getSystemPrincipal()
    );
  } finally {
    MockRegistrar.unregister(cid);
  }
  Assert.equal(handled.length, 1);
  Assert.equal(handled[0][0], TEST_SCHEME);
  Assert.equal(handled[0][1], uri("three").spec);
  Assert.ok(handled[0][2].isSystemPrincipal);
  Assert.equal(handled[0][3], null);
});

add_task(async function test_chooser_52_ask() {
  let chooser = Cc[CHOOSER_CONTRACT].createInstance(
    Ci.nsIContentDispatchChooser
  );
  Assert.ok(chooser instanceof Ci.nsIContentDispatchChooser153);
  Assert.equal(typeof chooser.ask, "function");
  Assert.equal(typeof chooser.handleURI, "function");

  // With a preferred application and no need to ask, 52 ask() launches it.
  let { promise, resolve } = Promise.withResolvers();
  let app = {
    QueryInterface: ChromeUtils.generateQI(["nsIHandlerApp"]),
    name: "52 app",
    detailedDescription: "",
    equals(aOther) {
      return aOther == this;
    },
    launchWithURI(aURI, aWindowContext) {
      resolve([aURI.spec, aWindowContext]);
    },
  };
  let handler = Cc["@mozilla.org/uriloader/external-protocol-service;1"]
    .getService(Ci.nsIExternalProtocolService)
    .getProtocolHandlerInfo(TEST_SCHEME);
  handler.preferredApplicationHandler = app;
  handler.preferredAction = Ci.nsIHandlerInfo.useHelperApp;
  handler.alwaysAskBeforeHandling = false;

  chooser.ask(
    handler,
    null,
    uri("four"),
    Ci.nsIContentDispatchChooser.REASON_CANNOT_HANDLE
  );
  Assert.deepEqual(await promise, [uri("four").spec, null]);
});
