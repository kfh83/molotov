/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

// The chrome registry interfaces as 52 declared them, beside their 153 twins.

registerManifests([do_get_file("data/test_chrome_registry_52.manifest")]);

function freshRegistry(iface) {
  return Cc["@mozilla.org/chrome/chrome-registry;1"].getService(iface);
}

add_task(function test_iids() {
  Assert.equal(
    Ci.nsIChromeRegistry.number,
    "{249fb5ad-ae29-4e2c-a728-ba5cf464d188}"
  );
  Assert.equal(
    Ci.nsIXULChromeRegistry.number,
    "{93251ddf-5e85-4172-ac2a-31780562974f}"
  );
  Assert.equal(
    Ci.nsIToolkitChromeRegistry.number,
    "{8727651c-9530-45a0-b81e-0e0690c30c50}"
  );
  for (let name of [
    "nsIChromeRegistry153",
    "nsIXULChromeRegistry153",
    "nsIToolkitChromeRegistry153",
  ]) {
    Assert.ok(name in Ci, name);
    Assert.notEqual(Ci[name].number, Ci[name.slice(0, -3)].number);
  }
  // wrappersEnabled is [notxpcom]: not reachable from script.
  Assert.ok(!("wrappersEnabled" in freshRegistry(Ci.nsIChromeRegistry)));
});

add_task(function test_52_members() {
  let cr = freshRegistry(Ci.nsIToolkitChromeRegistry);
  cr.checkForNewChrome();

  for (let name of [
    "reloadChrome",
    "getSelectedLocale",
    "refreshSkins",
    "canLoadURLRemotely",
    "mustLoadURLRemotely",
    "checkForOSAccessibility",
  ]) {
    Assert.equal(typeof cr[name], "function", name);
  }

  Assert.equal(cr.getSelectedLocale("test52a"), "en-US");
  Assert.equal(cr.getSelectedLocale("test52a", true), "en-US");
  Assert.throws(
    () => cr.getSelectedLocale("nonexistent52"),
    /NS_ERROR_FILE_NOT_FOUND/
  );

  let uri = spec => Services.io.newURI(spec);
  Assert.equal(cr.canLoadURLRemotely(uri("chrome://test52a/content/")), false);
  Assert.equal(cr.mustLoadURLRemotely(uri("chrome://test52a/content/")), false);
  Assert.equal(cr.canLoadURLRemotely(uri("chrome://test52b/content/")), true);
  Assert.equal(cr.mustLoadURLRemotely(uri("chrome://test52b/content/")), false);
  Assert.equal(cr.canLoadURLRemotely(uri("chrome://test52c/content/")), true);
  Assert.equal(cr.mustLoadURLRemotely(uri("chrome://test52c/content/")), true);

  // Without windows these only flush caches.
  cr.refreshSkins();
  cr.checkForOSAccessibility();

  Assert.ok(cr instanceof Ci.nsIToolkitChromeRegistry153);
  let locales = Array.from(
    cr.QueryInterface(Ci.nsIToolkitChromeRegistry153).getLocalesForPackage(
      "test52a"
    )
  );
  Assert.deepEqual(locales, ["en-US"]);
  Assert.equal(
    cr
      .QueryInterface(Ci.nsIChromeRegistry153)
      .convertChromeURL(uri("chrome://test52a/content/x.js")).spec.length > 0,
    true
  );
});
