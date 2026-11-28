// nsIPermissionManager and nsIPermission are declared as in Firefox 52: the
// manager has the URI-based add/remove/testPermission/testExactPermission,
// getAllForURI, the enumerator, testPermissionFromWindow, updateExpireTime and
// refreshPermission, with `string` permission types. The later declarations
// live on as nsIPermissionManager153 (removePermissionsWithAttributes153 is the
// three-argument removePermissionsWithAttributes) and nsIPermission153
// (modificationTime, browserId). The permission manager's class info lists
// nsIPermissionManager153 first, so members both declare resolve to the
// ACString form, which behaves the same from script.

"use strict";

const TYPE = "test-nsIPermissionManager-52";

function uri(spec) {
  return Services.io.newURI(spec);
}

function principalFor(spec) {
  return Services.scriptSecurityManager.createContentPrincipal(uri(spec), {});
}

add_setup(function () {
  do_get_profile();
});

add_task(function test_interfaces() {
  Assert.equal(
    Ci.nsIPermissionManager.number,
    "{4dcb3851-eba2-4e42-b236-82d2596fca22}"
  );
  Assert.notEqual(
    Ci.nsIPermissionManager153.number,
    Ci.nsIPermissionManager.number
  );
  Assert.equal(
    Ci.nsIPermission.number,
    "{bb409a51-2371-4fea-9dc9-b7286a458b8c}"
  );
  Assert.notEqual(Ci.nsIPermission153.number, Ci.nsIPermission.number);

  // 52 constants only; the later ones live on nsIPermissionManager153.
  Assert.equal(Ci.nsIPermissionManager.EXPIRE_TIME, 2);
  Assert.equal(Ci.nsIPermissionManager.EXPIRE_POLICY, undefined);
  Assert.equal(Ci.nsIPermissionManager.MAX_VALID_ACTION, undefined);
  Assert.equal(Ci.nsIPermissionManager153.EXPIRE_POLICY, 3);

  Assert.ok(Services.perms instanceof Ci.nsIPermissionManager);
  Assert.ok(Services.perms instanceof Ci.nsIPermissionManager153);
  for (const name of [
    "add",
    "remove",
    "testPermission",
    "testExactPermission",
    "testPermissionFromWindow",
    "getAllForURI",
    "enumerator",
    "updateExpireTime",
    "refreshPermission",
    "removePermissionsWithAttributes",
    "removePermissionsWithAttributes153",
    "getAllForPrincipal",
  ]) {
    Assert.ok(name in Services.perms, name);
  }
});

add_task(function test_uri_members() {
  const pm = Services.perms;
  const site = uri("https://example.com/");
  const sub = uri("https://sub.example.com/");

  pm.add(site, TYPE, pm.ALLOW_ACTION);
  Assert.equal(pm.testPermission(site, TYPE), pm.ALLOW_ACTION);
  Assert.equal(pm.testExactPermission(site, TYPE), pm.ALLOW_ACTION);
  Assert.equal(pm.testPermission(sub, TYPE), pm.ALLOW_ACTION);
  Assert.equal(pm.testExactPermission(sub, TYPE), pm.UNKNOWN_ACTION);

  // The URI members act on the content principal with default attributes.
  const principal = principalFor("https://example.com/");
  Assert.equal(
    pm.testPermissionFromPrincipal(principal, TYPE),
    pm.ALLOW_ACTION
  );

  let found = [];
  const forURI = pm.getAllForURI(site);
  while (forURI.hasMoreElements()) {
    found.push(forURI.getNext().QueryInterface(Ci.nsIPermission).type);
  }
  Assert.ok(found.includes(TYPE));

  found = [];
  const all = pm.enumerator;
  while (all.hasMoreElements()) {
    found.push(all.getNext().QueryInterface(Ci.nsIPermission).type);
  }
  Assert.ok(found.includes(TYPE));

  const pm153 = pm.QueryInterface(Ci.nsIPermissionManager153);
  Assert.ok(pm153.getAllForPrincipal(principal).some(p => p.type == TYPE));

  const perm = pm.getPermissionObject(principal, TYPE, true);
  Assert.equal(perm.capability, pm.ALLOW_ACTION);
  Assert.ok(perm.matchesURI(site, true));
  Assert.ok(perm instanceof Ci.nsIPermission153);
  Assert.ok(perm.modificationTime > 0);
  Assert.equal(perm.browserId, 0);

  pm.remove(site, TYPE);
  Assert.equal(pm.testPermission(site, TYPE), pm.UNKNOWN_ACTION);
});

add_task(function test_updateExpireTime() {
  const pm = Services.perms;
  const principal = principalFor("https://expire.example.org/");
  const now = Date.now();

  pm.addFromPrincipal(
    principal,
    TYPE,
    pm.ALLOW_ACTION,
    pm.EXPIRE_TIME,
    now + 100000
  );
  pm.updateExpireTime(principal, TYPE, true, now + 300000, now + 200000);
  Assert.equal(
    pm.getPermissionObject(principal, TYPE, true).expireTime,
    now + 200000
  );

  Assert.throws(
    () => pm.updateExpireTime(principal, TYPE, true, now - 1000, now + 1000),
    /NS_ERROR_ILLEGAL_VALUE/ // NS_ERROR_INVALID_ARG's alias
  );

  pm.removeFromPrincipal(principal, TYPE);
  Assert.equal(pm.getPermissionObject(principal, TYPE, true), null);
});

add_task(function test_removePermissionsWithAttributes() {
  const pm = Services.perms;
  const principal = principalFor("https://attrs.example.net/");
  pm.addFromPrincipal(principal, TYPE, pm.ALLOW_ACTION);
  Assert.equal(
    pm.testPermissionFromPrincipal(principal, TYPE),
    pm.ALLOW_ACTION
  );

  // 52 one-argument form; an empty pattern matches every permission.
  pm.removePermissionsWithAttributes("{}");
  Assert.equal(
    pm.testPermissionFromPrincipal(principal, TYPE),
    pm.UNKNOWN_ACTION
  );

  const other = TYPE + "-kept";
  pm.addFromPrincipal(principal, TYPE, pm.ALLOW_ACTION);
  pm.addFromPrincipal(principal, other, pm.ALLOW_ACTION);
  pm.removePermissionsWithAttributes153("{}", [TYPE], []);
  Assert.equal(
    pm.testPermissionFromPrincipal(principal, TYPE),
    pm.UNKNOWN_ACTION
  );
  Assert.equal(
    pm.testPermissionFromPrincipal(principal, other),
    pm.ALLOW_ACTION
  );
  pm.removeFromPrincipal(principal, other);
});

add_task(function test_refreshPermission() {
  // refreshPermission is a content-process operation, as in 52.
  Assert.throws(
    () => Services.perms.refreshPermission(),
    /NS_ERROR_FAILURE/
  );
});
