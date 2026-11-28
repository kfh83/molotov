// The update interfaces are declared as in Firefox 52; later declarations
// live on the nsIUpdate*153 twins, which the same objects implement.

const { CheckerService, UpdateManager } = ChromeUtils.importESModule(
  "resource://gre/modules/UpdateService.sys.mjs"
);

function freshWrapper(obj, iface) {
  let array = Cc["@mozilla.org/array;1"].createInstance(Ci.nsIMutableArray);
  // The 52 nsIMutableArray.appendElement requires the weak flag.
  array.appendElement(obj, false);
  return array.queryElementAt(0, iface);
}

add_task(async function test_iids() {
  // The update manager reads the update directory (UpdRootD), which the
  // common AUS test setup provides.
  setupTestCommon();
  const iids = {
    nsIUpdatePatch: "{dc8fb8a9-3a53-4031-9469-2a5197ea30e7}",
    nsIUpdate: "{e094c045-f4ff-41fd-92da-cd2effd2c7c9}",
    nsIUpdateCheckListener: "{4aa2b4bb-39ea-407b-98ff-89f19134d4c0}",
    nsIUpdateChecker: "{877ace25-8bc5-452a-8586-9c1cf2871994}",
    nsIUpdateProcessor: "{74439497-d796-4915-8cef-3dfe43027e4d}",
    nsIUpdateManager: "{0f1098e9-a447-4af9-b030-6f8f35c85f89}",
  };
  for (let [name, iid] of Object.entries(iids)) {
    Assert.equal(Ci[name].number, iid, name);
    if (name != "nsIUpdateCheckListener") {
      Assert.ok(Ci[name + "153"], name + "153");
      Assert.notEqual(Ci[name + "153"].number, iid);
    }
  }
  Assert.equal(Ci.nsIUpdateChecker.CURRENT_SESSION, 2);
  Assert.equal(Ci.nsIUpdateChecker.BACKGROUND_CHECK, undefined);
  Assert.equal(Ci.nsIUpdateChecker153.BACKGROUND_CHECK, 1);
});

add_task(async function test_checker() {
  let checker = freshWrapper(new CheckerService(), Ci.nsIUpdateChecker);
  Assert.ok("stopChecking" in checker);
  Assert.ok(!("getUpdateURL" in checker));
  Assert.ok(!("stopAllChecks" in checker));
  checker.stopChecking(Ci.nsIUpdateChecker.CURRENT_CHECK);
  Assert.ok(checker instanceof Ci.nsIUpdateChecker153);
  Assert.equal(typeof checker.checkForUpdates153, "function");
});

add_task(async function test_manager() {
  let um = freshWrapper(new UpdateManager(), Ci.nsIUpdateManager);
  Assert.ok(!("getReadyUpdate" in um));
  Assert.ok(!("cleanupActiveUpdates" in um));
  Assert.ok("cleanupActiveUpdate" in um);
  Assert.equal(um.updateCount, 0);
  Assert.equal(um.activeUpdate, null);
  Assert.ok(um instanceof Ci.nsIUpdateManager153);
});

add_task(async function test_processor() {
  let processor = Cc["@mozilla.org/updates/update-processor;1"].createInstance(
    Ci.nsIUpdateProcessor
  );
  Assert.ok("processUpdate" in processor);
  Assert.ok(!("waitForProcessExit" in processor));
  Assert.ok(processor instanceof Ci.nsIUpdateProcessor153);
  Assert.ok("processUpdate153" in processor);

  await doTestFinish();
});
