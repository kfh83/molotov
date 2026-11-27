// nsIMemoryReporter, nsIMemoryReporterCallback and nsIMemoryReporterManager
// are declared as in Firefox 52; the later manager members live on
// nsIMemoryReporterManager153, which the same service implements.

function collect(getReports) {
  return new Promise(resolve => {
    let count = 0;
    getReports(
      () => count++,
      () => resolve(count)
    );
  });
}

add_task(async function test_memoryReporterManager_52() {
  Assert.equal(
    Ci.nsIMemoryReporter.number,
    "{92a36db1-46bd-4fe6-988e-47db47236d8b}"
  );
  Assert.equal(
    Ci.nsIMemoryReporterCallback.number,
    "{62ef0e1c-dbd6-11e3-aa75-3c970e9f4238}"
  );
  Assert.ok(!("nsIHandleReportCallback" in Ci));
  Assert.ok(!("nsIMemoryReporter153" in Ci));

  const mgr = Cc["@mozilla.org/memory-reporter-manager;1"].getService(
    Ci.nsIMemoryReporterManager
  );
  Assert.equal(
    Ci.nsIMemoryReporterManager.number,
    "{2998574d-8993-407a-b1a5-8ad7417653e1}"
  );
  Assert.ok(!("JSMainRuntimeRealmsSystem" in mgr));
  Assert.ok(!("JSMainRuntimeRealmsUser" in mgr));
  Assert.ok(!("getReportsExtended" in mgr));
  Assert.ok("lowMemoryEventsVirtual" in mgr);
  Assert.throws(() => mgr.lowMemoryEventsVirtual, /NS_ERROR_NOT_AVAILABLE/);

  const reports = await collect((handle, finish) =>
    mgr.getReports(handle, null, finish, null, false)
  );
  Assert.greater(reports, 0);

  const mgr153 = mgr.QueryInterface(Ci.nsIMemoryReporterManager153);
  Assert.notEqual(
    Ci.nsIMemoryReporterManager153.number,
    Ci.nsIMemoryReporterManager.number
  );
  Assert.equal(typeof mgr153.JSMainRuntimeRealmsSystem, "number");
  Assert.equal(typeof mgr153.JSMainRuntimeRealmsUser, "number");

  const reports153 = await collect((handle, finish) =>
    mgr153.getReportsExtended(handle, null, finish, null, false, false, "")
  );
  Assert.greater(reports153, 0);
});
