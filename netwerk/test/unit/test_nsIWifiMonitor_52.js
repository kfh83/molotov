// nsIWifiMonitor and nsIWifiListener are declared as in Firefox 52:
// startWatching(listener) and onChange(accessPoints, length). The later
// declarations live on as nsIWifiMonitor153 (startWatching153 with the
// polling flag, hasWifiAdapter) and nsIWifiListener153 (onChange153 with an
// Array). The monitor calls onChange153 on listeners that implement
// nsIWifiListener153 and onChange otherwise.

"use strict";

function run_test() {
  Assert.equal(
    Ci.nsIWifiMonitor.number,
    "{f289701e-d9af-4685-bc2f-e4226ff7c018}"
  );
  Assert.notEqual(Ci.nsIWifiMonitor153.number, Ci.nsIWifiMonitor.number);
  Assert.equal(
    Ci.nsIWifiListener.number,
    "{bcd4bede-f4a5-4a62-9071-d7a60174e376}"
  );
  Assert.notEqual(Ci.nsIWifiListener153.number, Ci.nsIWifiListener.number);

  if (!Cc["@mozilla.org/wifi/monitor;1"]) {
    info("No wifi monitor in this build");
    return;
  }

  // A fresh wrapper reached through the 52 interface only.
  const monitor = Cc["@mozilla.org/wifi/monitor;1"].getService(
    Ci.nsIWifiMonitor
  );
  Assert.ok("startWatching" in monitor);
  Assert.ok("stopWatching" in monitor);
  Assert.ok(!("startWatching153" in monitor));

  const listener52 = {
    QueryInterface: ChromeUtils.generateQI(["nsIWifiListener"]),
    onChange(accessPoints, length) {
      Assert.equal(accessPoints.length, length);
    },
    onError() {},
  };
  monitor.startWatching(listener52);
  monitor.stopWatching(listener52);
  // 52 removes an unknown listener without complaint.
  monitor.stopWatching(listener52);

  Assert.ok(monitor instanceof Ci.nsIWifiMonitor153);
  Assert.ok("startWatching153" in monitor);

  const listener153 = {
    QueryInterface: ChromeUtils.generateQI([
      "nsIWifiListener",
      "nsIWifiListener153",
    ]),
    onChange153(accessPoints) {
      Assert.ok(Array.isArray(accessPoints));
    },
    onChange() {
      Assert.ok(false, "nsIWifiListener153 listeners get onChange153");
    },
    onError() {},
  };
  monitor.startWatching153(listener153, false);
  monitor.stopWatching(listener153);
}
