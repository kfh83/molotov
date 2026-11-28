// nsICookieService is declared as in Firefox 52: getCookieString(uri, channel),
// setCookieString(uri, prompt, cookie, channel), getCookieStringFromHttp(uri,
// firstURI, channel), setCookieStringFromHttp(uri, firstURI, prompt, cookie,
// serverTime, channel), and the network.cookie.lifetimePolicy constants. The
// later declaration lives on as nsICookieService153, whose two- and
// three-argument HTTP members are getCookieStringFromHttp153 and
// setCookieStringFromHttp153.

"use strict";

const { TestUtils } = ChromeUtils.importESModule(
  "resource://testing-common/TestUtils.sys.mjs"
);

const HOST = "service52.example.com";

function freshWrapperHas(iface, names) {
  const sb = Cu.Sandbox(Services.scriptSecurityManager.getSystemPrincipal(), {
    freshCompartment: true,
  });
  sb.names = names;
  return Cu.evalInSandbox(
    `const cs = Components.classes["@mozilla.org/cookieService;1"]
       .getService(Components.interfaces.${iface});
     names.map(n => n in cs);`,
    sb,
    undefined,
    "resource://gre/modules/test_nsICookieService_52.js"
  );
}

add_setup(function () {
  do_get_profile();
  Services.prefs.setIntPref("network.cookie.cookieBehavior", 0);
  Services.prefs.setBoolPref(
    "network.cookieJarSettings.unblocked_for_testing",
    true
  );
  registerCleanupFunction(() => {
    Services.prefs.clearUserPref("network.cookie.cookieBehavior");
    Services.prefs.clearUserPref(
      "network.cookieJarSettings.unblocked_for_testing"
    );
    Services.cookies.removeAll();
  });
});

add_task(function test_interfaces() {
  Assert.equal(
    Ci.nsICookieService.number,
    "{1e94e283-2811-4f43-b947-d22b1549d824}"
  );
  Assert.equal(
    Ci.nsICookieService153.number,
    "{207f3a80-3692-4a85-b090-f9a0bb8280e2}"
  );

  Assert.equal(Ci.nsICookieService.BEHAVIOR_ACCEPT, 0);
  Assert.equal(Ci.nsICookieService.BEHAVIOR_REJECT_FOREIGN, 1);
  Assert.equal(Ci.nsICookieService.BEHAVIOR_REJECT, 2);
  Assert.equal(Ci.nsICookieService.BEHAVIOR_LIMIT_FOREIGN, 3);
  Assert.equal(Ci.nsICookieService.ACCEPT_NORMALLY, 0);
  Assert.equal(Ci.nsICookieService.ACCEPT_SESSION, 2);
  Assert.equal(Ci.nsICookieService.ACCEPT_FOR_N_DAYS, 3);
  Assert.equal(Ci.nsICookieService.BEHAVIOR_REJECT_TRACKER, undefined);
  Assert.equal(Ci.nsICookieService.BEHAVIOR_PARTITION_FOREIGN, undefined);

  Assert.equal(Ci.nsICookieService153.BEHAVIOR_REJECT_TRACKER, 4);
  Assert.equal(Ci.nsICookieService153.BEHAVIOR_PARTITION_FOREIGN, 5);
  Assert.equal(Ci.nsICookieService153.BEHAVIOR_LAST, 5);
  Assert.equal(Ci.nsICookieService153.ACCEPT_SESSION, undefined);

  const cs = Cc["@mozilla.org/cookieService;1"].getService();
  Assert.ok(cs instanceof Ci.nsICookieService);
  Assert.ok(cs instanceof Ci.nsICookieService153);

  const names52 = [
    "getCookieString",
    "setCookieString",
    "getCookieStringFromHttp",
    "setCookieStringFromHttp",
  ];
  const names153 = [
    "getCookieStringFromHttp153",
    "setCookieStringFromHttp153",
    "runInTransaction",
  ];
  Assert.deepEqual(
    freshWrapperHas("nsICookieService", names52),
    names52.map(() => true)
  );
  Assert.deepEqual(
    freshWrapperHas("nsICookieService", names153),
    names153.map(() => false)
  );
  Assert.deepEqual(
    freshWrapperHas("nsICookieService153", names153),
    names153.map(() => true)
  );
  Assert.deepEqual(
    freshWrapperHas("nsICookieService153", ["getCookieString", "setCookieString"]),
    [false, false]
  );
});

add_task(function test_round_trip_without_channel() {
  const cs = Services.cookies.QueryInterface(Ci.nsICookieService);
  const uri = Services.io.newURI(`http://${HOST}/`);

  Assert.equal(cs.getCookieString(uri, null), null, "no cookies yet");

  cs.setCookieString(uri, null, "foo=bar", null);
  Assert.equal(cs.getCookieString(uri, null), "foo=bar");

  // HttpOnly cookies are only set from HTTP and only reach HTTP.
  cs.setCookieString(uri, null, "nope=1; HttpOnly", null);
  cs.setCookieStringFromHttp(uri, null, null, "hot=dog; HttpOnly", null, null);
  Assert.equal(cs.getCookieString(uri, null), "foo=bar");
  Assert.equal(
    cs.getCookieStringFromHttp(uri, null, null),
    "foo=bar; hot=dog"
  );

  // 52 accepted several cookies separated by newlines.
  cs.setCookieString(uri, null, "a=1\nb=2", null);
  Assert.equal(cs.getCookieString(uri, null), "foo=bar; a=1; b=2");

  Services.cookies.removeAll();
});

add_task(function test_round_trip_with_channel() {
  const cs = Services.cookies.QueryInterface(Ci.nsICookieService);
  const uri = Services.io.newURI(`http://${HOST}/`);
  const channel = NetUtil.newChannel({
    uri,
    loadUsingSystemPrincipal: true,
    contentPolicyType: Ci.nsIContentPolicy.TYPE_DOCUMENT,
  });

  cs.setCookieStringFromHttp(uri, uri, null, "c=3", null, channel);
  Assert.equal(cs.getCookieStringFromHttp(uri, uri, channel), "c=3");
  Assert.equal(cs.getCookieStringFromHttp153(uri, channel), "c=3");

  cs.setCookieStringFromHttp153(uri, "d=4", channel);
  Assert.equal(cs.getCookieString(uri, channel), "c=3; d=4");

  Services.cookies.removeAll();
});

add_task(async function test_cookie_changed_subject() {
  const cs = Services.cookies.QueryInterface(Ci.nsICookieService);
  const uri = Services.io.newURI(`http://${HOST}/`);

  const changed = TestUtils.topicObserved("cookie-changed");
  cs.setCookieString(uri, null, "observed=yes", null);
  const [subject, data] = await changed;

  // 52 observers received the cookie as the subject and the action as data.
  Assert.equal(data, "added");
  Assert.ok(subject instanceof Ci.nsICookie2);
  Assert.equal(subject.QueryInterface(Ci.nsICookie2).name, "observed");
  // Later observers read the nsICookieNotification.
  const notification = subject.QueryInterface(Ci.nsICookieNotification);
  Assert.equal(
    notification.action,
    Ci.nsICookieNotification.COOKIE_ADDED
  );
  Assert.equal(notification.cookie.name, "observed");

  const cleared = TestUtils.topicObserved("cookie-changed");
  Services.cookies.removeAll();
  Assert.equal((await cleared)[1], "cleared");
});
