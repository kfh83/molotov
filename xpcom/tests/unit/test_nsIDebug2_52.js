// nsIDebug2 is declared as in Firefox 52; rustPanic, rustLog and
// crashWithOOM live on nsIDebug2153, which the same service implements.

function run_test() {
  const debug = Cc["@mozilla.org/xpcom/debug;1"].getService(Ci.nsIDebug2);
  Assert.equal(Ci.nsIDebug2.number, "{9641dc15-10fb-42e3-a285-18be90a5c10b}");
  Assert.ok(!("rustPanic" in debug));
  Assert.ok(!("rustLog" in debug));
  Assert.ok(!("crashWithOOM" in debug));
  Assert.equal(typeof debug.isDebugBuild, "boolean");
  Assert.equal(typeof debug.isDebuggerAttached, "boolean");

  const debug153 = debug.QueryInterface(Ci.nsIDebug2153);
  Assert.notEqual(Ci.nsIDebug2153.number, Ci.nsIDebug2.number);
  Assert.ok("rustPanic" in debug153);
  Assert.ok("rustLog" in debug153);
  Assert.ok("crashWithOOM" in debug153);
  Assert.equal(debug153.assertionCount, debug.assertionCount);
  debug153.rustLog("test_nsIDebug2_52", "rustLog through nsIDebug2153");
}
