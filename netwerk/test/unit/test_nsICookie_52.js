// nsICookie is declared as in Firefox 52 (deprecated status and policy, expires
// in seconds) and nsICookie2 : nsICookie is back (rawHost, isSession, isHttpOnly,
// creationTime, lastAccessed, and expiry in seconds). The later declaration
// lives on as nsICookie153, whose expires153 and expiry153 count milliseconds.

"use strict";

const HOST = "cookie52.example.com";

function freshCookieHas(names) {
  const sb = Cu.Sandbox(Services.scriptSecurityManager.getSystemPrincipal(), {
    freshCompartment: true,
  });
  sb.names = names;
  return Cu.evalInSandbox(
    `const Ci = Components.interfaces;
     const cm = Components.classes["@mozilla.org/cookiemanager;1"]
       .getService(Ci.nsICookieManager);
     let found = null;
     const e = cm.enumerator;
     while (e.hasMoreElements()) {
       const c = e.getNext().QueryInterface(Ci.nsICookie);
       if (c.host == "${HOST}") {
         found = c;
       }
     }
     names.map(n => n in found);`,
    sb,
    undefined,
    "resource://gre/modules/test_nsICookie_52.js"
  );
}

function enumerate52() {
  const cookies = [];
  const e = Services.cookies.QueryInterface(Ci.nsICookieManager).enumerator;
  while (e.hasMoreElements()) {
    cookies.push(e.getNext().QueryInterface(Ci.nsICookie));
  }
  return cookies;
}

add_setup(function () {
  do_get_profile();
  Services.prefs.setIntPref("network.cookie.cookieBehavior", 0);
  registerCleanupFunction(() => {
    Services.prefs.clearUserPref("network.cookie.cookieBehavior");
    Services.cookies.removeAll();
  });
});

add_task(function test_interfaces() {
  Assert.equal(
    Ci.nsICookie.number,
    "{adf0db5e-211e-45a3-be14-4486ac430a58}"
  );
  Assert.equal(
    Ci.nsICookie2.number,
    "{05c420e5-03d0-4c7b-a605-df7ebe5ca326}"
  );
  Assert.equal(
    Ci.nsICookie153.number,
    "{a28a200c-597b-4f91-8d94-bdd0b3d68631}"
  );

  Assert.equal(Ci.nsICookie.STATUS_UNKNOWN, 0);
  Assert.equal(Ci.nsICookie.STATUS_ACCEPTED, 1);
  Assert.equal(Ci.nsICookie.STATUS_DOWNGRADED, 2);
  Assert.equal(Ci.nsICookie.STATUS_FLAGGED, 3);
  Assert.equal(Ci.nsICookie.STATUS_REJECTED, 4);
  Assert.equal(Ci.nsICookie.POLICY_UNKNOWN, 0);
  Assert.equal(Ci.nsICookie.POLICY_NONE, 1);
  Assert.equal(Ci.nsICookie.POLICY_NO_CONSENT, 2);
  Assert.equal(Ci.nsICookie.POLICY_IMPLICIT_CONSENT, 3);
  Assert.equal(Ci.nsICookie.POLICY_EXPLICIT_CONSENT, 4);
  Assert.equal(Ci.nsICookie.POLICY_NO_II, 5);
  Assert.equal(Ci.nsICookie2.STATUS_UNKNOWN, 0);

  // The later constants live on nsICookie153 only.
  Assert.equal(Ci.nsICookie.SAMESITE_LAX, undefined);
  Assert.equal(Ci.nsICookie.SCHEME_HTTPS, undefined);
  Assert.equal(Ci.nsICookie153.SAMESITE_NONE, 0);
  Assert.equal(Ci.nsICookie153.SAMESITE_LAX, 1);
  Assert.equal(Ci.nsICookie153.SAMESITE_STRICT, 2);
  Assert.equal(Ci.nsICookie153.SAMESITE_UNSET, 256);
  Assert.equal(Ci.nsICookie153.SCHEME_HTTPS, 2);
  Assert.equal(Ci.nsICookie153.STATUS_UNKNOWN, undefined);
});

add_task(function test_fresh_wrapper() {
  Services.cookies
    .QueryInterface(Ci.nsICookieService)
    .setCookieString(
      Services.io.newURI(`http://${HOST}/`),
      null,
      "fresh=1; max-age=1000",
      null
    );

  const names52 = [
    "name",
    "value",
    "isDomain",
    "host",
    "path",
    "isSecure",
    "expires",
    "status",
    "policy",
    "originAttributes",
  ];
  const names153 = [
    "rawHost",
    "expiry",
    "expiry153",
    "expires153",
    "isSession",
    "isHttpOnly",
    "creationTime",
    "updateTime",
    "lastAccessed",
    "sameSite",
    "schemeMap",
    "isPartitioned",
  ];
  Assert.deepEqual(
    freshCookieHas(names52),
    names52.map(() => true),
    "52 nsICookie members on a fresh nsICookie wrapper"
  );
  Assert.deepEqual(
    freshCookieHas(names153),
    names153.map(() => false),
    "nsICookie2 and nsICookie153 members are absent from a fresh nsICookie wrapper"
  );

  Services.cookies.removeAll();
});

add_task(function test_values() {
  const before = Date.now();
  Services.cookies
    .QueryInterface(Ci.nsICookieService)
    .setCookieString(
      Services.io.newURI(`http://${HOST}/dir/page`),
      null,
      "a=b; path=/dir; max-age=1000",
      null
    );

  const cookies = enumerate52();
  Assert.equal(cookies.length, 1);
  const cookie = cookies[0];

  Assert.ok(cookie instanceof Ci.nsICookie);
  Assert.ok(cookie instanceof Ci.nsICookie2);
  Assert.ok(cookie instanceof Ci.nsICookie153);

  Assert.equal(cookie.name, "a");
  Assert.equal(cookie.value, "b");
  Assert.equal(cookie.host, HOST);
  Assert.equal(cookie.path, "/dir");
  Assert.ok(!cookie.isDomain);
  Assert.ok(!cookie.isSecure);
  Assert.equal(cookie.status, Ci.nsICookie.STATUS_UNKNOWN);
  Assert.equal(cookie.policy, Ci.nsICookie.POLICY_UNKNOWN);
  Assert.equal(cookie.originAttributes.userContextId, 0);

  // 52 counts expires and expiry in seconds; the 153 twins in milliseconds.
  const cookie2 = cookie.QueryInterface(Ci.nsICookie2);
  Assert.equal(cookie2.rawHost, HOST);
  Assert.ok(!cookie2.isSession);
  Assert.ok(!cookie2.isHttpOnly);
  Assert.greaterOrEqual(cookie2.expiry, Math.floor(before / 1000) + 999);
  Assert.lessOrEqual(cookie2.expiry, Math.ceil(Date.now() / 1000) + 1000);
  Assert.equal(cookie.expires, cookie2.expiry);
  Assert.greater(cookie2.creationTime, 0);
  Assert.greater(cookie2.lastAccessed, 0);

  const cookie153 = cookie.QueryInterface(Ci.nsICookie153);
  Assert.equal(cookie2.expiry, Math.floor(cookie153.expiry153 / 1000));
  Assert.equal(cookie153.expires153, cookie153.expiry153);
  Assert.equal(cookie153.sameSite, Ci.nsICookie153.SAMESITE_UNSET);

  // Cookies the 153 manager hands out are nsICookie153 wrappers.
  const [later] = Services.cookies.cookies;
  Assert.ok("expiry153" in later);
  Assert.equal(later.expiry153, cookie153.expiry153);

  Services.cookies.removeAll();
});

add_task(function test_session_cookie() {
  Services.cookies
    .QueryInterface(Ci.nsICookieService)
    .setCookieString(Services.io.newURI(`http://${HOST}/`), null, "s=1", null);

  const [cookie] = enumerate52();
  Assert.equal(cookie.expires, 0, "expires = 0 is a session cookie");
  Assert.ok(cookie.QueryInterface(Ci.nsICookie2).isSession);

  Services.cookies.removeAll();
});
