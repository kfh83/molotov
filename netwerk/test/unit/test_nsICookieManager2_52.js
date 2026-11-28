// nsICookieManager2 is declared as in Firefox 52. Its members are exercised on
// a fresh wrapper obtained through nsICookieManager2, where the 52 member
// names resolve to the 52 declaration.

"use strict";

const HOST = "manager2.example.com";
const FUTURE = Math.floor(Date.now() / 1000) + 3600;

function freshManager2() {
  const sb = Cu.Sandbox(Services.scriptSecurityManager.getSystemPrincipal(), {
    freshCompartment: true,
  });
  return Cu.evalInSandbox(
    `Components.classes["@mozilla.org/cookiemanager;1"]
       .getService(Components.interfaces.nsICookieManager2);`,
    sb,
    undefined,
    "resource://gre/modules/test_nsICookieManager2_52.js"
  );
}

function names(enumerator) {
  const result = [];
  while (enumerator.hasMoreElements()) {
    result.push(enumerator.getNext().QueryInterface(Ci.nsICookie2).name);
  }
  return result.sort();
}

add_setup(function () {
  do_get_profile();
  registerCleanupFunction(() => {
    Services.cookies.removeAll();
  });
});

add_task(function test_interface() {
  Assert.equal(
    Ci.nsICookieManager2.number,
    "{daf0caa7-b431-4b4d-ba51-08c179bb9dfe}"
  );
  const cm = Cc["@mozilla.org/cookiemanager;1"].getService();
  Assert.ok(cm instanceof Ci.nsICookieManager2);
  Assert.ok(cm instanceof Ci.nsICookieManager);
  Assert.ok(Services.cookies instanceof Ci.nsICookieManager2);
});

add_task(function test_add_count_exists() {
  const cm = freshManager2();

  cm.add(HOST, "/", "a", "1", false, false, false, FUTURE, {});
  // Without origin attributes 52 warned and used the default ones.
  cm.add(HOST, "/", "b", "2", false, true, true, FUTURE);
  cm.add(HOST, "/", "p", "3", false, false, false, FUTURE, {
    privateBrowsingId: 1,
  });

  Assert.equal(cm.countCookiesFromHost(HOST), 2);
  Assert.deepEqual(names(cm.getCookiesFromHost(HOST)), ["a", "b"]);
  Assert.deepEqual(names(cm.getCookiesFromHost(HOST, {})), ["a", "b"]);
  Assert.deepEqual(
    names(cm.getCookiesFromHost(HOST, { privateBrowsingId: 1 })),
    ["p"]
  );

  const cookie = cm
    .getCookiesFromHost(HOST)
    .getNext()
    .QueryInterface(Ci.nsICookie2);
  Assert.ok(cm.cookieExists(cookie));
  Assert.ok(cm.cookieExists(cookie, {}));
  Assert.ok(!cm.cookieExists(cookie, { userContextId: 7 }));

  // Expiry is in seconds.
  const b = [...cm.getCookiesFromHost(HOST)]
    .map(c => c.QueryInterface(Ci.nsICookie2))
    .find(c => c.name == "b");
  Assert.ok(b.isHttpOnly);
  Assert.ok(b.isSession);
  Assert.equal(b.expiry, FUTURE);

  // NS_ERROR_INVALID_ARG, reported under its alias NS_ERROR_ILLEGAL_VALUE.
  Assert.throws(
    () => cm.add(HOST, "/", "x", "y", false, false, false, FUTURE, 1),
    /NS_ERROR_ILLEGAL_VALUE/
  );

  cm.removeAll();
  Services.cookies.removeCookiesWithOriginAttributes(
    JSON.stringify({ privateBrowsingId: 1 })
  );
});

add_task(function test_origin_attributes_pattern() {
  const cm = freshManager2();
  cm.add(HOST, "/", "c1", "v", false, false, false, FUTURE, {
    userContextId: 1,
  });
  cm.add(HOST, "/", "c2", "v", false, false, false, FUTURE, {
    userContextId: 2,
  });
  cm.add("other.example.org", "/", "c3", "v", false, false, false, FUTURE, {
    userContextId: 1,
  });

  const pattern = JSON.stringify({ userContextId: 1 });
  Assert.deepEqual(names(cm.getCookiesWithOriginAttributes(pattern)), [
    "c1",
    "c3",
  ]);
  Assert.deepEqual(names(cm.getCookiesWithOriginAttributes(pattern, HOST)), [
    "c1",
  ]);

  cm.removeCookiesWithOriginAttributes(pattern, HOST);
  Assert.deepEqual(names(cm.getCookiesWithOriginAttributes(pattern)), ["c3"]);
  cm.removeCookiesWithOriginAttributes(pattern);
  Assert.deepEqual(names(cm.getCookiesWithOriginAttributes(pattern)), []);
  cm.removeCookiesWithOriginAttributes(JSON.stringify({ userContextId: 2 }));
});

add_task(function test_import_cookies() {
  const file = do_get_profile().clone();
  file.append("cookies52.txt");
  const lines = [
    "# Netscape HTTP Cookie File",
    `.import.example.com\tTRUE\t/\tFALSE\t${FUTURE}\tdomainCookie\tv1`,
    `#HttpOnly_import.example.com\tFALSE\t/p\tTRUE\t${FUTURE}\thttpOnly\tv\t2`,
    `import.example.com\tFALSE\t/\tFALSE\t1\texpired\tv`,
    `import.example.com:80\tFALSE\t/\tFALSE\t${FUTURE}\tport\tv`,
    "malformed line",
    "",
  ];
  const stream = Cc["@mozilla.org/network/file-output-stream;1"].createInstance(
    Ci.nsIFileOutputStream
  );
  stream.init(file, -1, -1, 0);
  const data = lines.join("\n");
  stream.write(data, data.length);
  stream.close();

  const cm = freshManager2();
  cm.importCookies(file);

  const cookies = [...cm.getCookiesFromHost("import.example.com")].map(c =>
    c.QueryInterface(Ci.nsICookie2)
  );
  Assert.deepEqual(cookies.map(c => c.name).sort(), [
    "domainCookie",
    "httpOnly",
  ]);
  const httpOnly = cookies.find(c => c.name == "httpOnly");
  Assert.ok(httpOnly.isHttpOnly);
  Assert.ok(httpOnly.isSecure);
  Assert.equal(httpOnly.path, "/p");
  Assert.equal(httpOnly.value, "v\t2");
  Assert.equal(httpOnly.expiry, FUTURE);
  const domain = cookies.find(c => c.name == "domainCookie");
  Assert.ok(domain.isDomain);
  Assert.equal(domain.host, ".import.example.com");

  cm.removeAll();
  file.remove(false);
});
