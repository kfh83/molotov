// nsIStringBundle and nsIStringBundleService are declared as in Firefox 52.
// The later declarations live on as nsIStringBundle153 (GetStringFromID153,
// GetStringFromName153, formatStringFromName153, asyncPreload) and
// nsIStringBundleService153, implemented by the same objects.

"use strict";

function bundleURL() {
  return Services.io.newFileURI(do_get_file("strres.properties")).spec;
}

add_task(function test_iids() {
  Assert.equal(
    Ci.nsIStringBundle.number,
    "{d85a17c2-aa7c-11d2-9b8c-00805f8a16d9}"
  );
  Assert.equal(
    Ci.nsIStringBundleService.number,
    "{d85a17c0-aa7c-11d2-9b8c-00805f8a16d9}"
  );
  Assert.notEqual(Ci.nsIStringBundle153.number, Ci.nsIStringBundle.number);
  Assert.notEqual(
    Ci.nsIStringBundleService153.number,
    Ci.nsIStringBundleService.number
  );
});

add_task(function test_bundle_52_and_153() {
  let sbs = Cc["@mozilla.org/intl/stringbundle;1"].getService(
    Ci.nsIStringBundleService
  );
  let bundle = sbs.createBundle(bundleURL());
  Assert.ok(bundle instanceof Ci.nsIStringBundle);
  Assert.ok(bundle instanceof Ci.nsIStringBundle153);

  Assert.equal(bundle.GetStringFromName("file"), "File");
  Assert.equal(bundle.GetStringFromName("loyal"), "\u5fe0\u5fc3");
  Assert.equal(bundle.GetStringFromID(123), "onetwothree");
  Assert.equal(
    bundle.formatStringFromName("hello", ["World"], 1),
    "Hello World"
  );
  Assert.equal(bundle.formatStringFromID(123, [], 0), "onetwothree");
  // 52's form takes the parameter count.
  Assert.throws(
    () => bundle.formatStringFromName("hello", ["World"]),
    /Not enough arguments/
  );

  Assert.equal(bundle.GetStringFromName153("trout"), "\u9cdf\u9b5a");
  Assert.equal(bundle.GetStringFromID153(123), "onetwothree");
  Assert.equal(
    bundle.formatStringFromName153("hello", ["World"]),
    "Hello World"
  );
  Assert.equal(typeof bundle.asyncPreload, "function");

  let keys = [];
  let elements = bundle.getSimpleEnumeration();
  while (elements.hasMoreElements()) {
    keys.push(elements.getNext().QueryInterface(Ci.nsIPropertyElement).key);
  }
  Assert.ok(keys.includes("hello"));
});

add_task(function test_service_52() {
  let sbs = Services.strings;
  Assert.ok(sbs instanceof Ci.nsIStringBundleService);
  Assert.ok(sbs instanceof Ci.nsIStringBundleService153);
  Assert.equal(typeof sbs.createExtensibleBundle, "function");
  Assert.equal(typeof sbs.formatStatusMessage, "function");

  Services.catMan.addCategoryEntry(
    "test-strres-52",
    bundleURL(),
    "",
    false,
    true
  );
  let ext = sbs.createExtensibleBundle("test-strres-52");
  Assert.ok(ext instanceof Ci.nsIStringBundle);
  Assert.equal(ext.GetStringFromName("file"), "File");
  Assert.equal(ext.GetStringFromID(123), "onetwothree");
  Assert.equal(ext.formatStringFromName("hello", ["World"], 1), "Hello World");
  Assert.throws(() => ext.GetStringFromName("missing"), /NS_ERROR_FAILURE/);
  // A 52-only object: none of the later members.
  Assert.ok(!("formatStringFromName153" in ext));
  Assert.ok(!("GetStringFromName153" in ext));
  Assert.ok(!("asyncPreload" in ext));

  Assert.equal(
    sbs.formatStatusMessage(Cr.NS_OK, "already formatted"),
    "already formatted"
  );
  Assert.throws(
    () => sbs.formatStatusMessage(Cr.NS_OK, null),
    /NS_ERROR_FAILURE/
  );
  // NS_NET_STATUS_RESOLVING_HOST
  let message = sbs.formatStatusMessage(0x804b0003, "example.com");
  Assert.ok(message.includes("example.com"), message);

  sbs.flushBundles();
});
