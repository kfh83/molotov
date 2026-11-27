// nsIProcess is declared as in Firefox 52; later additions live on
// nsIProcess153, which the same object implements.

function run_test() {
  const process = Cc["@mozilla.org/process/util;1"].createInstance(
    Ci.nsIProcess
  );
  Assert.equal(Ci.nsIProcess.number, "{609610de-9954-4a63-8a7c-346350a86403}");
  Assert.ok(!("startHidden" in process));
  Assert.ok(!("noShell" in process));
  Assert.ok("runwAsync" in process);

  const process153 = process.QueryInterface(Ci.nsIProcess153);
  Assert.notEqual(Ci.nsIProcess153.number, Ci.nsIProcess.number);
  process153.startHidden = true;
  process153.noShell = true;
  Assert.ok(process153.startHidden);
  Assert.ok(process153.noShell);
}
