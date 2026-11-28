"use strict";

// The 52 nsIIOService family beside the later declarations (nsIFoo153).

function check52(iface, iid, present, absent) {
  Assert.equal(Ci[iface].number, iid, iface + " keeps its 52 IID");
  for (let name of present) {
    Assert.ok(name in Ci[iface], iface + " has " + name);
  }
  for (let name of absent) {
    Assert.ok(!(name in Ci[iface]), iface + " lacks " + name);
  }
}

add_task(function test_iids_and_constants() {
  check52(
    "nsIIOService",
    "{4286de5a-b2ea-446f-8f70-e2a461f42694}",
    [],
    []
  );
  check52(
    "nsIProtocolHandler",
    "{a87210e6-7c8c-41f7-864d-df809015193e}",
    ["URI_SAFE_TO_LOAD_IN_SECURE_CONTEXT", "URI_FETCHABLE_BY_ANYONE"],
    ["URI_IS_POTENTIALLY_TRUSTWORTHY", "DYNAMIC_URI_FLAGS"]
  );
  Assert.equal(Ci.nsIProtocolHandler.URI_SYNC_LOAD_IS_OK, 1 << 17);
  Assert.equal(Ci.nsIProtocolHandler153.URI_SYNC_LOAD_IS_OK, 1 << 16);
  check52(
    "nsINetUtil",
    "{fe2625ec-b884-4df1-b39c-9e830e47aa94}",
    [],
    ["ESCAPE_URL_APPLE_EXTRA"]
  );
  check52(
    "nsIAboutModule",
    "{c0c19db9-1b5a-4ac5-b656-ed6f8149fa48}",
    ["URI_SAFE_FOR_UNTRUSTED_CONTENT"],
    ["IS_SECURE_CHROME_UI"]
  );
  Assert.ok("IS_SECURE_CHROME_UI" in Ci.nsIAboutModule153);
  check52(
    "nsISpeculativeConnect",
    "{d74a17ac-5b8a-4824-a309-b1f04a3c4aed}",
    [],
    []
  );
  check52(
    "nsIFileProtocolHandler",
    "{1fb25bd5-4354-4dcd-8d97-621b7b3ed2e4}",
    [],
    []
  );
  check52(
    "nsIResProtocolHandler",
    "{241d34ac-9ed5-46d7-910c-7a9d914aa0c5}",
    [],
    []
  );
  check52(
    "nsISubstitutingProtocolHandler",
    "{154c64fd-a69e-4105-89f8-bd7dfe621372}",
    [],
    ["ALLOW_CONTENT_ACCESS"]
  );
  check52(
    "nsIProxiedProtocolHandler",
    "{3756047a-fa2b-4b45-9948-3b5f8fc375e7}",
    [],
    []
  );
});

add_task(function test_io_service_members() {
  let ios = Cc["@mozilla.org/network/io-service;1"].getService(
    Ci.nsIIOService
  );
  Assert.equal(typeof ios.newChannel2, "function");
  Assert.equal(typeof ios.newChannelFromURI2, "function");
  // The IO service is a singleton whose wrapper earlier code reached through
  // nsIIOService153, so the absence check runs on the interface.
  Assert.ok(!("getDefaultPort" in Ci.nsIIOService));

  let ios153 = ios.QueryInterface(Ci.nsIIOService153);
  Assert.equal(ios153.getDefaultPort("https"), 443);

  // 52 flags vs 153 flags for the same scheme.
  let flags52 = ios.getProtocolFlags("resource");
  let flags153 = ios153.getProtocolFlags153("resource");
  Assert.ok(flags153 & Ci.nsIProtocolHandler153.URI_IS_UI_RESOURCE);
  Assert.ok(flags52 & Ci.nsIProtocolHandler.URI_IS_UI_RESOURCE);
  Assert.equal(
    !!(flags52 & Ci.nsIProtocolHandler.URI_SYNC_LOAD_IS_OK),
    !!(flags153 & Ci.nsIProtocolHandler153.URI_SYNC_LOAD_IS_OK)
  );

  let uri = ios.newURI("resource://gre/modules/NetUtil.sys.mjs");
  let util = ios.QueryInterface(Ci.nsINetUtil);
  Assert.ok(
    util.protocolHasFlags(uri, Ci.nsIProtocolHandler.URI_IS_UI_RESOURCE)
  );
  Assert.equal(util.parseAttributePolicyString("no-referrer"), 1);
  Assert.equal(util.toImmutableURI(uri), uri);

  // 52 channel creation without loadInfo arguments uses the system principal.
  let chan = ios.newChannel("data:text/plain,hello", null, null);
  Assert.ok(chan.loadInfo.loadingPrincipal.isSystemPrincipal);
  let chan2 = ios.newChannel2(
    "data:text/plain,hello",
    null,
    null,
    null,
    Services.scriptSecurityManager.getSystemPrincipal(),
    null,
    Ci.nsILoadInfo.SEC_ALLOW_CROSS_ORIGIN_DATA_IS_NULL,
    Ci.nsIContentPolicy.TYPE_OTHER
  );
  Assert.equal(chan2.URI.spec, "data:text/plain,hello");
});

add_task(function test_protocol_handlers() {
  let ios = Cc["@mozilla.org/network/io-service;1"].getService(
    Ci.nsIIOService
  );
  let file = ios.getProtocolHandler("file");
  Assert.ok(file instanceof Ci.nsIProtocolHandler);
  Assert.equal(file.defaultPort, -1);
  Assert.ok(file.protocolFlags & Ci.nsIProtocolHandler.URI_IS_LOCAL_FILE);
  let fph = file.QueryInterface(Ci.nsIFileProtocolHandler);
  let dir = do_get_cwd();
  let spec = fph.getURLSpecFromDir(dir);
  Assert.ok(spec.startsWith("file:///"));
  let fileURI = file.newURI(spec);
  Assert.equal(fileURI.spec, spec);
  let fileChan = file.newChannel(fileURI);
  Assert.ok(fileChan.loadInfo.loadingPrincipal.isSystemPrincipal);
  Assert.ok(file.QueryInterface(Ci.nsIProtocolHandler153));
  Assert.equal(typeof file.QueryInterface(Ci.nsIFileProtocolHandler153).readShellLink, "function");

  let res = ios
    .getProtocolHandler("resource")
    .QueryInterface(Ci.nsIResProtocolHandler);
  res.setSubstitution("test52", ios.newFileURI(dir));
  Assert.ok(res.hasSubstitution("test52"));
  Assert.equal(
    res.resolveURI(ios.newURI("resource://test52/x")),
    spec + "x"
  );
  res.setSubstitution("test52", null);
  Assert.ok(!res.hasSubstitution("test52"));

  let http = ios.getProtocolHandler("https");
  Assert.equal(http.defaultPort, 443);
  Assert.ok(http.QueryInterface(Ci.nsIProxiedProtocolHandler));
});

add_task(function test_about_module() {
  let blank = Cc["@mozilla.org/network/protocol/about;1?what=blank"].getService(
    Ci.nsIAboutModule
  );
  let flags = blank.getURIFlags(Services.io.newURI("about:blank"));
  Assert.ok(flags & Ci.nsIAboutModule.URI_SAFE_FOR_UNTRUSTED_CONTENT);
  Assert.ok(blank.QueryInterface(Ci.nsIAboutModule153));
});

add_task(function test_legacy_contract_handler() {
  // A 52-style script protocol handler registered by contract ID.
  let handler = {
    scheme: "test52proto",
    defaultPort: -1,
    get wrappedJSObject() {
      return this;
    },
    protocolFlags:
      Ci.nsIProtocolHandler.URI_NORELATIVE |
      Ci.nsIProtocolHandler.URI_NOAUTH |
      Ci.nsIProtocolHandler.URI_LOADABLE_BY_ANYONE |
      Ci.nsIProtocolHandler.URI_SYNC_LOAD_IS_OK,
    newURI(spec) {
      return Services.io.newURI("data:text/plain,52");
    },
    newChannel2(uri, loadInfo) {
      let chan = Services.io.newChannelFromURIWithLoadInfo(
        Services.io.newURI("data:text/plain,52"),
        loadInfo
      );
      return chan;
    },
    newChannel(uri) {
      throw Components.Exception("", Cr.NS_ERROR_NOT_IMPLEMENTED);
    },
    allowPort() {
      return false;
    },
    QueryInterface: ChromeUtils.generateQI(["nsIProtocolHandler"]),
  };
  let factory = {
    createInstance(outer, iid) {
      return handler.QueryInterface(iid);
    },
    QueryInterface: ChromeUtils.generateQI(["nsIFactory"]),
  };
  let registrar = Components.manager.QueryInterface(Ci.nsIComponentRegistrar);
  let cid = Services.uuid.generateUUID();
  registrar.registerFactory(
    cid,
    "test52proto",
    "@mozilla.org/network/protocol;1?name=test52proto",
    factory
  );

  let ios153 = Services.io.QueryInterface(Ci.nsIIOService153);
  let flags153 = ios153.getProtocolFlags153("test52proto");
  Assert.ok(flags153 & Ci.nsIProtocolHandler153.URI_SYNC_LOAD_IS_OK);
  Assert.ok(flags153 & Ci.nsIProtocolHandler153.URI_LOADABLE_BY_ANYONE);
  // The IO service hands out the registered handler, not the wrapper it
  // keeps for 153 callers.
  Assert.equal(
    Services.io.getProtocolHandler("test52proto").wrappedJSObject,
    handler
  );
  Assert.equal(Services.io.getProtocolHandler("test52proto").scheme, "test52proto");

  registrar.unregisterFactory(cid, factory);
});
