/* Any copyright is dedicated to the Public Domain.
   http://creativecommons.org/publicdomain/zero/1.0/ */

// nsIHangReport is declared as in Firefox 52; later versions' declaration
// lives on nsIHangReport153, which content-process hang reports implement too.

add_task(function test_hang_report_52() {
  Assert.equal(
    Ci.nsIHangReport.number,
    "{5fcffbb9-be62-49b1-b8a1-36e820787a74}"
  );
  Assert.equal(Ci.nsIHangReport.SLOW_SCRIPT, 1);
  Assert.equal(Ci.nsIHangReport.PLUGIN_HANG, 2);
  Assert.notEqual(Ci.nsIHangReport153.number, Ci.nsIHangReport.number);
  Assert.equal(Ci.nsIHangReport153.SLOW_SCRIPT, undefined);

  // A report that answers both twins passes through the observer service.
  const report = {
    hangType: Ci.nsIHangReport.SLOW_SCRIPT,
    scriptBrowser153: null,
    QueryInterface: ChromeUtils.generateQI([
      "nsIHangReport",
      "nsIHangReport153",
    ]),
  };
  let observed = null;
  const observer = subject => {
    observed = subject;
  };
  Services.obs.addObserver(observer, "test-hang-report-52");
  Services.obs.notifyObservers(report, "test-hang-report-52");
  Services.obs.removeObserver(observer, "test-hang-report-52");
  // JS observers receive an XPConnect wrapper around the JS report (as in 52).
  Assert.equal(observed.wrappedJSObject, report);
  Assert.equal(
    observed.QueryInterface(Ci.nsIHangReport).hangType,
    Ci.nsIHangReport.SLOW_SCRIPT
  );
  Assert.strictEqual(
    observed.QueryInterface(Ci.nsIHangReport153).scriptBrowser153,
    null
  );
});
