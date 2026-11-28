// nsIWebNavigationInfo is declared as in Firefox 52: isTypeSupported takes the
// nsIWebNavigation the request is made for, and PLUGIN is a possible answer.
// The later declaration lives on as nsIWebNavigationInfo153 (one-argument
// isTypeSupported153, no PLUGIN), implemented by the same native object.

"use strict";

add_task(function test_nsIWebNavigationInfo_52() {
  Assert.equal(
    Ci.nsIWebNavigationInfo.number,
    "{62a93afb-93a1-465c-84c8-0432264229de}"
  );
  Assert.notEqual(
    Ci.nsIWebNavigationInfo153.number,
    Ci.nsIWebNavigationInfo.number
  );
  Assert.equal(Ci.nsIWebNavigationInfo.PLUGIN, 2);
  Assert.equal(Ci.nsIWebNavigationInfo153.PLUGIN, undefined);
  Assert.equal(
    Ci.nsIWebNavigationInfo.OTHER,
    Ci.nsIWebNavigationInfo153.OTHER
  );

  let info = Cc["@mozilla.org/webnavigation-info;1"].getService(
    Ci.nsIWebNavigationInfo
  );
  Assert.ok("isTypeSupported" in info);
  Assert.ok(!("isTypeSupported153" in info));

  Assert.equal(
    info.isTypeSupported("text/html", null),
    Ci.nsIWebNavigationInfo.OTHER
  );
  Assert.equal(
    info.isTypeSupported("image/png", null),
    Ci.nsIWebNavigationInfo.IMAGE
  );
  Assert.equal(
    info.isTypeSupported("application/x-molotov-unknown", null),
    Ci.nsIWebNavigationInfo.UNSUPPORTED
  );
  // The 52 member needs the web navigation argument (null allowed).
  Assert.throws(
    () => info.isTypeSupported("text/html"),
    /NS_ERROR_XPC_NOT_ENOUGH_ARGS/
  );

  let windowlessBrowser = Services.appShell.createWindowlessBrowser(false);
  Assert.equal(
    info.isTypeSupported("text/html", windowlessBrowser),
    Ci.nsIWebNavigationInfo.OTHER
  );
  windowlessBrowser.close();

  let info153 = info.QueryInterface(Ci.nsIWebNavigationInfo153);
  Assert.equal(
    info153.isTypeSupported153("image/png"),
    Ci.nsIWebNavigationInfo153.IMAGE
  );
  Assert.equal(
    info153.isTypeSupported153("text/html"),
    Ci.nsIWebNavigationInfo153.OTHER
  );
});
