// nsICookieManager is declared as in Firefox 52: removeAll, the enumerator,
// remove(host, name, path, blocked, [optional] originAttributes) and
// usePrivateMode. The later declaration lives on as nsICookieManager153, where
// the four-argument remove is remove153. Services.cookies reflects both.

"use strict";

const HOST = "manager52.example.com";

function freshWrapperHas(iface, names) {
  const sb = Cu.Sandbox(Services.scriptSecurityManager.getSystemPrincipal(), {
    freshCompartment: true,
  });
  sb.names = names;
  return Cu.evalInSandbox(
    `const cm = Components.classes["@mozilla.org/cookiemanager;1"]
       .getService(Components.interfaces.${iface});
     names.map(n => n in cm);`,
    sb,
    undefined,
    "resource://gre/modules/test_nsICookieManager_52.js"
  );
}

function add153(name, attrs = {}) {
  const cv = Services.cookies.add(
    HOST,
    "/",
    name,
    "v",
    false,
    false,
    false,
    Date.now() + 100000,
    attrs,
    Ci.nsICookie153.SAMESITE_UNSET,
    Ci.nsICookie153.SCHEME_HTTP
  );
  Assert.equal(cv.result, Ci.nsICookieValidation.eOK);
}

function enumerateNames(cm) {
  const names = [];
  const e = cm.enumerator;
  while (e.hasMoreElements()) {
    names.push(e.getNext().QueryInterface(Ci.nsICookie).name);
  }
  return names.sort();
}

add_setup(function () {
  do_get_profile();
  registerCleanupFunction(() => {
    Services.cookies.removeAll();
  });
});

add_task(function test_interfaces() {
  Assert.equal(
    Ci.nsICookieManager.number.toLowerCase(),
    "{aaab6710-0f2c-11d5-a53b-0010a401eb10}"
  );
  Assert.equal(
    Ci.nsICookieManager153.number,
    "{33fba178-d199-4e4c-aeb8-671c02f85add}"
  );
  Assert.equal(
    Ci.nsIPrivateModeCallback.number,
    "{20709db8-8dad-4e45-b33e-6e7c761dfc5d}"
  );

  const cm = Cc["@mozilla.org/cookiemanager;1"].getService();
  Assert.ok(cm instanceof Ci.nsICookieManager);
  Assert.ok(cm instanceof Ci.nsICookieManager153);
  Assert.ok(Services.cookies instanceof Ci.nsICookieManager);
  Assert.ok(Services.cookies instanceof Ci.nsICookieManager153);

  const names52 = ["removeAll", "enumerator", "remove", "usePrivateMode"];
  const names153 = [
    "cookies",
    "sessionCookies",
    "add",
    "remove153",
    "cookieExists",
    "countCookiesFromHost",
    "getCookiesFromHost",
    "getCookiesWithOriginAttributes",
    "removeAllSince",
    "getCookieBehavior",
  ];
  Assert.deepEqual(
    freshWrapperHas("nsICookieManager", names52),
    names52.map(() => true)
  );
  Assert.deepEqual(
    freshWrapperHas("nsICookieManager", names153),
    names153.map(() => false)
  );
  Assert.deepEqual(
    freshWrapperHas("nsICookieManager153", ["removeAll", ...names153]),
    ["removeAll", ...names153].map(() => true)
  );
  Assert.deepEqual(
    freshWrapperHas("nsICookieManager153", [
      "enumerator",
      "usePrivateMode",
      "remove",
    ]),
    [false, false, false]
  );

  for (const name of [...names52, ...names153]) {
    Assert.ok(name in Services.cookies, `Services.cookies.${name}`);
  }
});

add_task(function test_enumerator_and_remove() {
  add153("one");
  add153("two");
  add153("three");

  const cm = Services.cookies.QueryInterface(Ci.nsICookieManager);
  Assert.deepEqual(enumerateNames(cm), ["one", "three", "two"]);

  // 52 remove with origin attributes.
  cm.remove(HOST, "one", "/", false, {});
  Assert.deepEqual(enumerateNames(cm), ["three", "two"]);

  // Without origin attributes 52 warned and used the default ones.
  cm.remove(HOST, "two", "/", false);
  Assert.deepEqual(enumerateNames(cm), ["three"]);

  // The 153 form is remove153.
  Services.cookies.remove153(HOST, "three", "/", {});
  Assert.deepEqual(enumerateNames(cm), []);

  // 52 returns NS_ERROR_INVALID_ARG, reported under its alias
  // NS_ERROR_ILLEGAL_VALUE.
  Assert.throws(
    () => cm.remove(HOST, "x", "/", false, 1),
    /NS_ERROR_ILLEGAL_VALUE/,
    "non-object origin attributes"
  );
});

add_task(function test_remove_blocked() {
  add153("blocked");
  const cm = Services.cookies.QueryInterface(Ci.nsICookieManager);
  cm.remove(HOST, "blocked", "/", true, {});

  const uri = Services.io.newURI(`http://${HOST}`);
  Assert.equal(
    Services.perms.testPermission(uri, "cookie"),
    Ci.nsICookiePermission.ACCESS_DENY,
    "blocked removal denies the host"
  );
  Assert.equal(Services.cookies.countCookiesFromHost(HOST, {}), 0);
  Services.perms.remove(uri, "cookie");
});

add_task(function test_use_private_mode() {
  add153("public");
  add153("private", { privateBrowsingId: 1 });

  const cm = Services.cookies.QueryInterface(Ci.nsICookieManager);
  Assert.deepEqual(enumerateNames(cm), ["public"]);

  let called = false;
  cm.usePrivateMode(true, () => {
    called = true;
    Assert.deepEqual(enumerateNames(cm), ["private"]);
    cm.removeAll();
    Assert.deepEqual(enumerateNames(cm), []);
  });
  Assert.ok(called);

  Assert.deepEqual(enumerateNames(cm), ["public"]);
  // NS_ERROR_INVALID_ARG, reported under its alias NS_ERROR_ILLEGAL_VALUE.
  Assert.throws(() => cm.usePrivateMode(false, null), /NS_ERROR_ILLEGAL_VALUE/);

  cm.removeAll();
  Assert.deepEqual(enumerateNames(cm), []);
});
