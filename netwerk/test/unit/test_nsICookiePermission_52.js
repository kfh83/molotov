// nsICookiePermission is declared as in Firefox 52, with setAccess, canAccess
// and canSetCookie and the ACCESS_ALLOW_FIRST_PARTY_ONLY and
// ACCESS_LIMIT_THIRD_PARTY constants, implemented by the
// @mozilla.org/cookie/permission;1 service. The later declaration, constants
// only, lives on as nsICookiePermission153.

"use strict";

const HOST = "permission52.example.com";

function freshWrapperHas(iface, names) {
  const sb = Cu.Sandbox(Services.scriptSecurityManager.getSystemPrincipal(), {
    freshCompartment: true,
  });
  sb.names = names;
  return Cu.evalInSandbox(
    `const cp = Components.classes["@mozilla.org/cookie/permission;1"]
       .getService(Components.interfaces.${iface});
     names.map(n => n in cp);`,
    sb,
    undefined,
    "resource://gre/modules/test_nsICookiePermission_52.js"
  );
}

function cookie2(header) {
  const uri = Services.io.newURI(`http://${HOST}/`);
  Services.cookies
    .QueryInterface(Ci.nsICookieService)
    .setCookieString(uri, null, header, null);
  const e = Services.cookies.QueryInterface(Ci.nsICookieManager).enumerator;
  while (e.hasMoreElements()) {
    const cookie = e.getNext().QueryInterface(Ci.nsICookie2);
    if (cookie.host == HOST) {
      return cookie;
    }
  }
  return null;
}

add_setup(function () {
  do_get_profile();
  Services.prefs.setIntPref("network.cookie.cookieBehavior", 0);
  registerCleanupFunction(() => {
    Services.prefs.clearUserPref("network.cookie.cookieBehavior");
    Services.prefs.clearUserPref("network.cookie.lifetimePolicy");
    Services.prefs.clearUserPref("network.cookie.lifetime.days");
    Services.perms.removeAll();
    Services.cookies.removeAll();
  });
});

add_task(function test_interfaces() {
  Assert.equal(
    Ci.nsICookiePermission.number,
    "{11ddd4ed-8f5b-40b3-b2a0-27c20ea1c88d}"
  );
  Assert.equal(
    Ci.nsICookiePermission153.number,
    "{2bf793c9-1576-4c50-b106-d0cba0ac7aee}"
  );

  Assert.equal(Ci.nsICookiePermission.ACCESS_DEFAULT, 0);
  Assert.equal(Ci.nsICookiePermission.ACCESS_ALLOW, 1);
  Assert.equal(Ci.nsICookiePermission.ACCESS_DENY, 2);
  Assert.equal(Ci.nsICookiePermission.ACCESS_SESSION, 8);
  Assert.equal(Ci.nsICookiePermission.ACCESS_ALLOW_FIRST_PARTY_ONLY, 9);
  Assert.equal(Ci.nsICookiePermission.ACCESS_LIMIT_THIRD_PARTY, 10);
  Assert.equal(Ci.nsICookiePermission153.ACCESS_SESSION, 8);
  Assert.equal(
    Ci.nsICookiePermission153.ACCESS_ALLOW_FIRST_PARTY_ONLY,
    undefined
  );

  const cp = Cc["@mozilla.org/cookie/permission;1"].getService();
  Assert.ok(cp instanceof Ci.nsICookiePermission);
  Assert.ok(cp instanceof Ci.nsICookiePermission153);

  const names = ["setAccess", "canAccess", "canSetCookie"];
  Assert.deepEqual(
    freshWrapperHas("nsICookiePermission", names),
    [true, true, true]
  );
  Assert.deepEqual(
    freshWrapperHas("nsICookiePermission153", names),
    [false, false, false]
  );
});

add_task(function test_access() {
  const cp = Cc["@mozilla.org/cookie/permission;1"].getService(
    Ci.nsICookiePermission
  );
  const uri = Services.io.newURI(`http://${HOST}/`);

  Assert.equal(cp.canAccess(uri, null), Ci.nsICookiePermission.ACCESS_DEFAULT);

  cp.setAccess(uri, Ci.nsICookiePermission.ACCESS_DENY);
  Assert.equal(
    Services.perms.testPermission(uri, "cookie"),
    Ci.nsICookiePermission.ACCESS_DENY
  );
  Assert.equal(cp.canAccess(uri, null), Ci.nsICookiePermission.ACCESS_DENY);

  // ACCESS_SESSION is reported as ACCESS_ALLOW.
  cp.setAccess(uri, Ci.nsICookiePermission.ACCESS_SESSION);
  Assert.equal(cp.canAccess(uri, null), Ci.nsICookiePermission.ACCESS_ALLOW);

  Services.perms.remove(uri, "cookie");
});

add_task(function test_can_set_cookie() {
  const cp = Cc["@mozilla.org/cookie/permission;1"].getService(
    Ci.nsICookiePermission
  );
  const uri = Services.io.newURI(`http://${HOST}/`);
  const cookie = cookie2("c=1; max-age=864000");
  Assert.ok(cookie);

  const nowInSec = Math.floor(Date.now() / 1000);
  const tenDays = nowInSec + 10 * 86400;

  // No permission and the default policy: accepted unchanged.
  let isSession = { value: false };
  let expiry = { value: tenDays };
  Assert.ok(cp.canSetCookie(uri, null, cookie, isSession, expiry));
  Assert.ok(!isSession.value);
  Assert.equal(expiry.value, tenDays);

  // A session permission downgrades the cookie.
  cp.setAccess(uri, Ci.nsICookiePermission.ACCESS_SESSION);
  Assert.ok(cp.canSetCookie(uri, null, cookie, isSession, expiry));
  Assert.ok(isSession.value);

  cp.setAccess(uri, Ci.nsICookiePermission.ACCESS_DENY);
  Assert.ok(!cp.canSetCookie(uri, null, cookie, { value: false }, expiry));
  Services.perms.remove(uri, "cookie");

  // network.cookie.lifetimePolicy = ACCEPT_FOR_N_DAYS limits the lifetime.
  Services.prefs.setIntPref("network.cookie.lifetime.days", 1);
  Services.prefs.setIntPref(
    "network.cookie.lifetimePolicy",
    Ci.nsICookieService.ACCEPT_FOR_N_DAYS
  );
  isSession = { value: false };
  expiry = { value: tenDays };
  Assert.ok(cp.canSetCookie(uri, null, cookie, isSession, expiry));
  Assert.ok(!isSession.value);
  Assert.lessOrEqual(expiry.value, Math.ceil(Date.now() / 1000) + 86400);
  Assert.greaterOrEqual(expiry.value, nowInSec + 86400);

  Services.prefs.clearUserPref("network.cookie.lifetimePolicy");
  Services.prefs.clearUserPref("network.cookie.lifetime.days");
});
