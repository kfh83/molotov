/* Any copyright is dedicated to the Public Domain.
 * https://creativecommons.org/publicdomain/zero/1.0/ */

// nsIBlocklistService is declared as in Firefox 52, with its synchronous
// add-on and plugin queries; nsIBlocklistService153 keeps the later declaration
// (STATE_MAX, isLoaded). The blocklist service implements both.

"use strict";

Services.prefs.setBoolPref("extensions.blocklist.useMLBF", true);

createAppInfo("xpcshell@tests.mozilla.org", "XPCShell", "1", "1");

const CONTRACT = "@mozilla.org/extensions/blocklist;1";

function freshHas(member) {
  const sb = Cu.Sandbox(Services.scriptSecurityManager.getSystemPrincipal(), {
    freshCompartment: true,
  });
  return Cu.evalInSandbox(
    `"${member}" in Components.classes["${CONTRACT}"]
       .getService(Components.interfaces.nsIBlocklistService)`,
    sb,
    undefined,
    "resource://gre/modules/test_nsIBlocklistService_52.js"
  );
}

add_setup(async function setup() {
  await promiseStartupManager();
  await AddonTestUtils.loadBlocklistRawData({
    extensionsMLBF: [
      {
        stash_time: 0,
        stash: {
          blocked: ["@blocked:1"],
          unblocked: [],
        },
      },
    ],
  });
});

add_task(function test_interfaces() {
  const bls = Ci.nsIBlocklistService;
  Assert.equal(bls.number, "{a6dcc76e-9f62-4cc1-a470-b483a1a6f096}");
  Assert.notEqual(Ci.nsIBlocklistService153.number, bls.number);
  Assert.equal(bls.STATE_OUTDATED, 3);
  Assert.equal(bls.STATE_VULNERABLE_UPDATE_AVAILABLE, 4);
  Assert.equal(bls.STATE_VULNERABLE_NO_UPDATE, 5);
  Assert.ok(!("STATE_MAX" in bls));
  Assert.equal(Ci.nsIBlocklistService153.STATE_MAX, 3);

  for (const member of [
    "isAddonBlocklisted",
    "getAddonBlocklistState",
    "getPluginBlocklistState",
    "getAddonBlocklistURL",
    "getPluginBlocklistURL",
    "getPluginInfoURL",
  ]) {
    Assert.ok(freshHas(member), member);
  }
  Assert.ok(!freshHas("isLoaded"));
});

add_task(function test_52_queries() {
  const service = Cc[CONTRACT].getService(Ci.nsIBlocklistService);
  const blocked = { id: "@blocked", version: "1" };
  const notBlocked = { id: "@blocked", version: "2" };

  Assert.equal(
    service.getAddonBlocklistState(blocked),
    Ci.nsIBlocklistService.STATE_BLOCKED
  );
  Assert.equal(
    service.getAddonBlocklistState(notBlocked, "1", "1"),
    Ci.nsIBlocklistService.STATE_NOT_BLOCKED
  );
  Assert.ok(service.isAddonBlocklisted(blocked));
  Assert.ok(!service.isAddonBlocklisted(notBlocked));
  Assert.ok(service.getAddonBlocklistURL(blocked));
  Assert.ok(!service.getAddonBlocklistURL(notBlocked));

  Assert.equal(
    service.getPluginBlocklistState(null),
    Ci.nsIBlocklistService.STATE_NOT_BLOCKED
  );
  Assert.ok(!service.getPluginBlocklistURL(null));
  Assert.ok(!service.getPluginInfoURL(null));
});

add_task(function test_153() {
  const service153 = Cc[CONTRACT].getService(Ci.nsIBlocklistService153);
  Assert.equal(typeof service153.isLoaded, "boolean");
  Assert.ok(Services.blocklist instanceof Ci.nsIBlocklistService);
  Assert.ok("isLoaded" in Services.blocklist);
  Assert.ok("getAddonBlocklistState" in Services.blocklist);
});
