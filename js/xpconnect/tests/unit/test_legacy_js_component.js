/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

// JS components registered through chrome.manifest component/contract/
// category lines and loaded through NSGetFactory, as in Firefox 52.

function run_test() {
  do_load_manifest("component_legacy.manifest");

  const contract1 = "@mozilla.org/tests/legacy-component;1";
  const contract2 = "@mozilla.org/tests/legacy-component;2";
  const cid1 = "{2f1d4b5e-6c3a-4e8b-9d7f-1a2b3c4d5e6f}";
  const cid2 = "{2f1d4b5e-6c3a-4e8b-9d7f-1a2b3c4d5e70}";

  // A contract line before its component line still registers.
  Assert.ok(contract1 in Components.classes);
  const registrar = Components.manager.QueryInterface(Ci.nsIComponentRegistrar);
  Assert.ok(registrar.isCIDRegistered(Components.ID(cid1)));

  let a = Cc[contract1].createInstance(Ci.nsISupports).wrappedJSObject;
  Assert.equal(a.cid, cid1);
  Assert.ok(a.componentURI.endsWith("/component_legacy.js"));

  const compMgr = Components.manager.QueryInterface(Ci.nsIComponentManager);
  let b = compMgr
    .getClassObject(Components.ID(cid2), Ci.nsIFactory)
    .createInstance(null, Ci.nsISupports).wrappedJSObject;
  Assert.equal(b.cid, cid2);

  Assert.equal(
    compMgr.createInstance(Components.ID(cid1), null, Ci.nsISupports)
      .wrappedJSObject.cid,
    cid1
  );
  Assert.equal(
    compMgr.createInstanceByContractID(contract2, null, Ci.nsISupports)
      .wrappedJSObject.cid,
    cid2
  );
  Assert.throws(
    () => compMgr.createInstance(Components.ID(cid1), {}, Ci.nsISupports),
    /NS_ERROR_NO_AGGREGATION/
  );

  // Both CIDs come from one file, which is evaluated once.
  Assert.equal(a.loadCount, 1);
  Assert.equal(b.loadCount, 1);
  Assert.equal(Cc[contract2].createInstance(Ci.nsISupports)
    .wrappedJSObject.loadCount, 1);

  let s1 = Cc[contract1].getService(Ci.nsISupports).wrappedJSObject;
  let s2 = Cc[contract1].getService(Ci.nsISupports).wrappedJSObject;
  Assert.equal(s1, s2);

  Assert.equal(
    Services.catMan.getCategoryEntry("legacy-component-test", "legacy-entry"),
    contract1
  );

  // A file without NSGetFactory registers but cannot be instantiated.
  Assert.throws(
    () => Cc["@mozilla.org/tests/legacy-component;3"].createInstance(
      Ci.nsISupports),
    /NS_ERROR_XPC_CI_RETURNED_FAILURE/
  );

  // The loader is reachable as the module-loader for .js files.
  Assert.equal(
    Services.catMan.getCategoryEntry("module-loader", "js"),
    "@mozilla.org/moz/jsloader;1"
  );
}
