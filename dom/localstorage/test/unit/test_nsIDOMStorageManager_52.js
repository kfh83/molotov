/**
 * Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/
 */

// nsIDOMStorageManager is declared as in Firefox 52; later additions live on
// nsIDOMStorageManager153, which the same object implements.

add_task(async function testSteps() {
  Assert.equal(
    Ci.nsIDOMStorageManager.number,
    "{a20c742e-3ed1-44fb-b897-4080a75b1662}"
  );
  Assert.equal(
    Ci.nsIDOMStorage.number,
    "{425a33f0-e0e9-45e7-a95f-9908bd6ae988}"
  );
  Assert.notEqual(
    Ci.nsIDOMStorageManager153.number,
    Ci.nsIDOMStorageManager.number
  );

  const manager = Cc["@mozilla.org/dom/localStorage-manager;1"].getService(
    Ci.nsIDOMStorageManager
  );
  Assert.ok("getLocalStorageForPrincipal" in manager);
  Assert.ok(!("createStorage153" in manager));

  const principal = getPrincipal("http://example.com");

  // The 52 shape: no storage principal argument.
  const storage = manager.createStorage(null, principal, "");
  Assert.ok(storage);
  storage.setItem("key52", "value52");

  const manager153 = manager.QueryInterface(Ci.nsIDOMStorageManager153);
  const storage153 = manager153.createStorage153(
    null,
    principal,
    principal,
    ""
  );
  Assert.equal(storage153.getItem("key52"), "value52");

  const legacy = manager.getLocalStorageForPrincipal(principal, "");
  Assert.equal(legacy.getItem("key52"), "value52");
  legacy.removeItem("key52");
});
