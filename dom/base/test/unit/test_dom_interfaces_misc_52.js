/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

"use strict";

// Firefox 52's apps, permission, settings, sidebar, canvas, geolocation,
// offline, SVG, XBL and XPath interfaces.

add_task(function test_scriptable_iids() {
  const iids = {
    mozIApplication: "{e76aa5e0-80b2-404f-bccc-1067828bb6ed}",
    mozIApplicationClearPrivateDataParams:
      "{ba0e6c8e-8c03-4b9b-8f9b-4fb14216f56e}",
    nsIAppsService: "{711cfab6-7b72-4aa2-a60c-17952ea05661}",
    nsIPermissionPromptService: "{e5f953b3-a6ca-444e-a88d-cdc81383741c}",
    nsISettingsService: "{d1ed155c-9f90-47bb-91c2-7eac54d69f4b}",
    nsISettingsServiceLock: "{d7a395a0-e292-11e1-834e-1761d57f5f99}",
    nsISettingsServiceCallback: "{aad47850-2e87-11e2-81c1-0800200c9a66}",
    nsISettingsTransactionCompleteCallback:
      "{f1b3d820-8e75-11e3-baa8-0800200c9a66}",
    nsIWebContentHandlerRegistrar: "{65a3fafd-0e4a-4b06-8b4e-6a611da63d98}",
  };
  for (let [name, iid] of Object.entries(iids)) {
    Assert.ok(name in Ci, name);
    Assert.equal(Ci[name].number, iid, name);
  }
});

add_task(function test_scriptable_members() {
  let names = ["registerContentHandler", "registerProtocolHandler"];
  // A JS implementation of the 52 interface reaches native code and back.
  let registrar = {
    QueryInterface: ChromeUtils.generateQI(["nsIWebContentHandlerRegistrar"]),
    registerContentHandler() {},
    registerProtocolHandler() {},
  };
  let supports = Cc["@mozilla.org/supports-interface-pointer;1"].createInstance(
    Ci.nsISupportsInterfacePointer
  );
  supports.data = registrar;
  let back = supports.data.QueryInterface(Ci.nsIWebContentHandlerRegistrar);
  for (let name of names) {
    Assert.equal(typeof back[name], "function", name);
  }
});

add_task(function test_nonscriptable_hidden() {
  // Not scriptable in 52 either.
  for (let name of [
    "nsIDOMCanvasRenderingContext2D",
    "nsIDOMWebGLRenderingContext",
    "nsIDOMGeoGeolocation",
    "nsIDOMOfflineResourceList",
    "nsIDOMSVGLength",
    "nsIDOMDocumentXBL",
    "nsIDOMXPathEvaluator",
    "nsIDOMXPathResult",
  ]) {
    Assert.ok(!(name in Ci), name);
  }
});

add_task(function test_components() {
  // 52's geolocation and XPath evaluator contracts.
  let geo = Cc["@mozilla.org/geolocation;1"].createInstance(Ci.nsISupports);
  Assert.ok(geo);
  let evaluator = Cc["@mozilla.org/dom/xpath-evaluator;1"].createInstance(
    Ci.nsISupports
  );
  Assert.ok(evaluator);
});
