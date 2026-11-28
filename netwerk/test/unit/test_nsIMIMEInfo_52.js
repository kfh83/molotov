/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

// nsIHandlerInfo, nsIMIMEInfo, nsIHandlerApp, nsILocalHandlerApp,
// nsIMIMEService and nsIMIMEHeaderParam are declared as in Firefox 52; later
// declarations live on the 153 twins, which the same objects implement.

"use strict";

const TEST_SCHEME = "molotovtest52";

add_setup(function () {
  do_get_profile();
});

add_task(function test_iids() {
  Assert.equal(
    Ci.nsIHandlerInfo.number,
    "{325e56a7-3762-4312-aec7-f1fcf84b4145}"
  );
  Assert.equal(Ci.nsIMIMEInfo.number, "{1c21acef-c7a1-40c6-9d40-a20480ee53a1}");
  Assert.equal(
    Ci.nsIHandlerApp.number,
    "{8bdf20a4-9170-4548-af52-78311a44f920}"
  );
  Assert.equal(
    Ci.nsILocalHandlerApp.number,
    "{d36b6329-52ae-4f45-80f4-b2536ae5f8b2}"
  );
  Assert.equal(
    Ci.nsIMIMEService.number,
    "{5b3675a1-02db-4f8f-a560-b34736635f47}"
  );
  Assert.equal(
    Ci.nsIMIMEHeaderParam.number,
    "{9c9252a1-fdaf-40a2-9c2b-a3dc45e28dde}"
  );
  for (let name of [
    "nsIHandlerInfo",
    "nsIMIMEInfo",
    "nsIHandlerApp",
    "nsILocalHandlerApp",
    "nsIMIMEService",
    "nsIMIMEHeaderParam",
  ]) {
    Assert.ok(Ci[name + "153"], `${name}153 exists`);
    Assert.notEqual(Ci[name + "153"].number, Ci[name].number);
  }
});

add_task(function test_mime_service() {
  let mime = Cc["@mozilla.org/mime;1"].getService(Ci.nsIMIMEService);
  for (let member of [
    "getFromTypeAndExtension",
    "getTypeFromExtension",
    "getTypeFromURI",
    "getTypeFromFile",
    "getPrimaryExtension",
  ]) {
    Assert.ok(member in mime, `nsIMIMEService has ${member}`);
  }
  for (let member of [
    "getDefaultTypeFromURI",
    "getMIMEInfoFromOS",
    "updateDefaultAppInfo",
    "getValidFileName",
    "validateFileNameForSaving",
    "VALIDATE_DEFAULT",
  ]) {
    Assert.ok(!(member in mime), `nsIMIMEService lacks ${member}`);
  }
  Assert.equal(mime.getTypeFromExtension("txt"), "text/plain");

  let mime153 = mime.QueryInterface(Ci.nsIMIMEService153);
  Assert.equal(Ci.nsIMIMEService153.VALIDATE_DEFAULT, 0);
  Assert.equal(
    mime153.validateFileNameForSaving(
      "a/b.txt",
      "text/plain",
      Ci.nsIMIMEService153.VALIDATE_SANITIZE_ONLY
    ),
    "a_b.txt"
  );
  Assert.equal(
    mime153.getDefaultTypeFromURI(Services.io.newURI("http://x/y.txt")),
    "text/plain"
  );
});

add_task(function test_mime_info() {
  let mime = Cc["@mozilla.org/mime;1"].getService(Ci.nsIMIMEService);
  let info = mime.getFromTypeAndExtension("text/plain", "txt");
  Assert.ok(info instanceof Ci.nsIHandlerInfo);
  Assert.ok("launchWithURI" in info);
  Assert.ok("launchWithFile" in info);
  Assert.ok(!("defaultExecutable" in info));
  Assert.ok(!("isCurrentAppOSDefault" in info));
  Assert.ok(!("launchWithURI153" in info));
  Assert.equal(info.MIMEType, "text/plain");

  let info153 = info.QueryInterface(Ci.nsIMIMEInfo153);
  Assert.ok(info153 instanceof Ci.nsIHandlerInfo153);
  Assert.ok("launchWithURI153" in info153);
  Assert.equal(typeof info153.isCurrentAppOSDefault(), "boolean");
  Assert.equal(info153.type, "text/plain");
  Assert.ok(info.equals(info153));
});

function getProtocolInfo() {
  let info = Cc["@mozilla.org/uriloader/external-protocol-service;1"]
    .getService(Ci.nsIExternalProtocolService)
    .getProtocolHandlerInfo(TEST_SCHEME);
  Assert.ok(!(info instanceof Ci.nsIMIMEInfo));
  Assert.ok(!(info instanceof Ci.nsIMIMEInfo153));
  info.preferredAction = Ci.nsIHandlerInfo.useHelperApp;
  return info;
}

add_task(function test_launch_52_handler_app() {
  let calls = [];
  let app52 = {
    QueryInterface: ChromeUtils.generateQI(["nsIHandlerApp"]),
    name: "52 app",
    detailedDescription: "",
    equals(aOther) {
      return aOther == this;
    },
    launchWithURI(aURI, aWindowContext) {
      calls.push([aURI.spec, aWindowContext]);
    },
  };

  let info = getProtocolInfo();
  info.preferredApplicationHandler = app52;
  let uri = Services.io.newURI(`${TEST_SCHEME}:one`);

  // 52 caller, 52-only handler app: adapter, then the 52 fallback.
  info.launchWithURI(uri);
  // 153 caller, 52-only handler app: the 52 fallback.
  info.QueryInterface(Ci.nsIHandlerInfo153).launchWithURI153(uri, null);

  Assert.deepEqual(calls, [
    [uri.spec, null],
    [uri.spec, null],
  ]);
});

add_task(function test_launch_153_handler_app() {
  let calls = [];
  let app = {
    QueryInterface: ChromeUtils.generateQI([
      "nsIHandlerApp",
      "nsIHandlerApp153",
    ]),
    name: "153 app",
    detailedDescription: "",
    equals(aOther) {
      return aOther == this;
    },
    launchWithURI() {
      calls.push("52");
    },
    launchWithURI153(aURI, aBrowsingContext) {
      calls.push(["153", aURI.spec, aBrowsingContext]);
    },
  };

  let info = getProtocolInfo();
  Assert.ok(!("launchWithURI153" in info));
  info.preferredApplicationHandler = app;
  let uri = Services.io.newURI(`${TEST_SCHEME}:two`);

  info.launchWithURI(uri);
  info.QueryInterface(Ci.nsIHandlerInfo153).launchWithURI153(uri, null);

  Assert.deepEqual(calls, [
    ["153", uri.spec, null],
    ["153", uri.spec, null],
  ]);
});

add_task(async function test_local_handler_app() {
  let app = Cc["@mozilla.org/uriloader/local-handler-app;1"].createInstance(
    Ci.nsILocalHandlerApp
  );
  Assert.ok(app instanceof Ci.nsIHandlerApp);
  Assert.ok("launchWithURI" in app);
  Assert.ok("parameterExists" in app);
  Assert.ok(!("prettyNameAsync" in app));
  Assert.ok(!("launchWithURI153" in app));

  app.executable = do_get_file("test_nsIMIMEInfo_52.js");
  app.appendParameter("-x");
  Assert.equal(app.parameterCount, 1);

  let app153 = app.QueryInterface(Ci.nsILocalHandlerApp153);
  Assert.ok(app153 instanceof Ci.nsIHandlerApp153);
  Assert.ok("launchWithURI153" in app153);
  Assert.ok(app.equals(app153));
  let promise = app153.prettyNameAsync();
  Assert.ok(promise instanceof Promise);
  await promise.catch(() => {});
});

add_task(function test_web_handler_app() {
  let app = Cc["@mozilla.org/uriloader/web-handler-app;1"].createInstance(
    Ci.nsIWebHandlerApp
  );
  Assert.ok(app instanceof Ci.nsIHandlerApp);
  Assert.ok(app instanceof Ci.nsIHandlerApp153);
});

add_task(function test_mime_header_param() {
  let param = Cc["@mozilla.org/network/mime-hdrparam;1"].getService(
    Ci.nsIMIMEHeaderParam
  );
  Assert.ok(!("getParameterInternal" in param));
  Assert.equal(
    param.getParameterHTTP(
      'attachment; filename="a.txt"',
      "filename",
      "",
      false,
      {}
    ),
    "a.txt"
  );
  let param153 = param.QueryInterface(Ci.nsIMIMEHeaderParam153);
  Assert.ok(!("getParameterInternal" in param153));
  Assert.equal(
    param153.getParameter("inline; name=x", "name", "", false, {}),
    "x"
  );
});
