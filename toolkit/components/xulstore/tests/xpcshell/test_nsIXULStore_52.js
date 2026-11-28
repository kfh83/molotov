/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

"use strict";

// nsIXULStore is declared as in Firefox 52; persist and removeDocument live on
// nsIXULStore153, which the same service implements.

add_task(function test_xulstore_52() {
  do_get_profile();

  Assert.equal(Ci.nsIXULStore.number, "{987c4b35-c426-4dd7-ad49-3c9fa4c65d20}");
  Assert.notEqual(Ci.nsIXULStore153.number, Ci.nsIXULStore.number);

  let store = Cc["@mozilla.org/xul/xulstore;1"].getService(Ci.nsIXULStore);
  let doc = "chrome://test/content/test_52.xhtml";
  store.setValue(doc, "main-window", "width", "800");
  Assert.ok(store.hasValue(doc, "main-window", "width"));
  Assert.equal(store.getValue(doc, "main-window", "width"), "800");

  let ids = store.getIDsEnumerator(doc);
  Assert.ok(ids.hasMore());
  Assert.equal(ids.getNext(), "main-window");

  store.QueryInterface(Ci.nsIXULStore153).removeDocument(doc);
  Assert.ok(!store.hasValue(doc, "main-window", "width"));
});
