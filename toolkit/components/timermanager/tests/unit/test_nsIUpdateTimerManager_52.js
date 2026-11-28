// nsIUpdateTimerManager is declared as in Firefox 52; later additions live on
// nsIUpdateTimerManager153, which the same service implements.

function run_test() {
  Assert.equal(
    Ci.nsIUpdateTimerManager.number,
    "{0765c92c-6145-4253-9db4-594d8023087e}"
  );
  Assert.notEqual(
    Ci.nsIUpdateTimerManager153.number,
    Ci.nsIUpdateTimerManager.number
  );

  const utm = Cc["@mozilla.org/updates/timer-manager;1"].getService(
    Ci.nsIUpdateTimerManager
  );
  Assert.ok("registerTimer" in utm);
  Assert.ok(!("unregisterTimer" in utm));
  Assert.ok(!("registerTimer153" in utm));
  Assert.ok(utm instanceof Ci.nsIUpdateTimerManager);
  Assert.ok(utm instanceof Ci.nsIUpdateTimerManager153);

  const prefBranch = "app.update.lastUpdateTime.";
  utm.registerTimer("test-52-timer", () => {}, 86400);
  Assert.equal(Services.prefs.getIntPref(prefBranch + "test-52-timer"), 0);

  const utm153 = utm.QueryInterface(Ci.nsIUpdateTimerManager153);
  utm153.registerTimer153("test-153-timer", () => {}, 86400, true);
  Assert.greater(Services.prefs.getIntPref(prefBranch + "test-153-timer"), 0);
  utm153.unregisterTimer("test-52-timer");
  utm153.unregisterTimer("test-153-timer");
}
