// nsITelemetry is declared as in Firefox 52; the later declaration lives on
// nsITelemetry153, which the telemetry service implements too.

add_task(async function test_interfaces() {
  Assert.equal(
    Ci.nsITelemetry.number,
    "{273d2dd0-6c63-475a-b864-cb65160a1909}"
  );
  Assert.notEqual(Ci.nsITelemetry153.number, Ci.nsITelemetry.number);

  Assert.equal(Ci.nsITelemetry.SCALAR_COUNT, 0);
  Assert.equal(Ci.nsITelemetry.DATASET_RELEASE_CHANNEL_OPTIN, 1);
  Assert.ok(!("SCALAR_TYPE_COUNT" in Ci.nsITelemetry));
  Assert.ok(!("DATASET_PRERELEASE_CHANNELS" in Ci.nsITelemetry));
  Assert.equal(Ci.nsITelemetry153.DATASET_PRERELEASE_CHANNELS, 1);

  const telemetry = Cc["@mozilla.org/base/telemetry;1"].getService(
    Ci.nsITelemetry
  );
  Assert.ok(telemetry instanceof Ci.nsITelemetry153);
  Assert.equal(typeof telemetry.registerAddonHistogram, "function");
  Assert.equal(typeof telemetry.snapshotBuiltinEvents, "function");
  Assert.equal(typeof telemetry.getSnapshotForHistograms, "function");
});

add_task(async function test_histograms() {
  Services.telemetry.canRecordExtended = true;

  const h = Services.telemetry.getHistogramById("TELEMETRY_TEST_COUNT");
  h.clear();
  h.add();
  h.add(2);
  Assert.equal(h.dataset(), Ci.nsITelemetry.DATASET_RELEASE_CHANNEL_OPTIN);
  const snapshot = h.snapshot();
  Assert.equal(snapshot.sum, 3);
  Assert.ok(Array.isArray(snapshot.counts));
  Assert.ok(Array.isArray(snapshot.ranges));

  const all = Services.telemetry.histogramSnapshots;
  Assert.ok("TELEMETRY_TEST_COUNT" in all);
  Assert.equal(all.TELEMETRY_TEST_COUNT.sum, 3);
  Assert.equal(all.TELEMETRY_TEST_COUNT.counts.length,
               all.TELEMETRY_TEST_COUNT.ranges.length);

  const keyed = Services.telemetry.getKeyedHistogramById(
    "TELEMETRY_TEST_KEYED_COUNT"
  );
  keyed.clear();
  keyed.add("a", 5);
  Assert.equal(keyed.snapshot("a").sum, 5);
  Assert.equal(
    Services.telemetry.keyedHistogramSnapshots.TELEMETRY_TEST_KEYED_COUNT.a.sum,
    5
  );

  const names = Services.telemetry.registeredHistograms(
    Ci.nsITelemetry.DATASET_RELEASE_CHANNEL_OPTIN,
    {}
  );
  Assert.ok(names.includes("TELEMETRY_TEST_COUNT"));
  Assert.ok(!names.includes("TELEMETRY_TEST_KEYED_COUNT"));
});

add_task(async function test_addon_histograms() {
  const id = "addon@test";
  Services.telemetry.registerAddonHistogram(
    id,
    "LINEAR",
    Ci.nsITelemetry.HISTOGRAM_LINEAR,
    1,
    10,
    10
  );
  Assert.throws(
    () =>
      Services.telemetry.registerAddonHistogram(
        id,
        "LINEAR",
        Ci.nsITelemetry.HISTOGRAM_LINEAR,
        1,
        10,
        10
      ),
    /NS_ERROR_FAILURE/
  );
  const h = Services.telemetry.getAddonHistogram(id, "LINEAR");
  h.add(4);
  Assert.equal(h.snapshot().sum, 4);
  Assert.equal(Services.telemetry.addonHistogramSnapshots[id].LINEAR.sum, 4);
  Services.telemetry.unregisterAddonHistograms(id);
  Assert.throws(
    () => Services.telemetry.getAddonHistogram(id, "LINEAR"),
    /NS_ERROR_ILLEGAL_VALUE/
  );
});

add_task(async function test_scalars() {
  Services.telemetry.clearScalars();
  Services.telemetry.scalarSet("telemetry.test.unsigned_int_kind", 3);
  Services.telemetry.scalarAdd("telemetry.test.unsigned_int_kind", 2);
  Services.telemetry.scalarSetMaximum("telemetry.test.unsigned_int_kind", 4);
  Services.telemetry.keyedScalarSetMaximum(
    "telemetry.test.keyed_unsigned_int",
    "k",
    7
  );
  const scalars = Services.telemetry.snapshotScalars(
    Ci.nsITelemetry.DATASET_RELEASE_CHANNEL_OPTIN,
    true
  );
  Assert.equal(scalars["telemetry.test.unsigned_int_kind"], 5);
  const keyed = Services.telemetry.snapshotKeyedScalars(
    Ci.nsITelemetry.DATASET_RELEASE_CHANNEL_OPTIN
  );
  Assert.equal(keyed["telemetry.test.keyed_unsigned_int"].k, 7);
  Assert.throws(
    () => Services.telemetry.scalarSet("telemetry.test.unknown", 1),
    /NS_ERROR_ILLEGAL_VALUE/
  );
});

add_task(async function test_events() {
  Services.telemetry.clearEvents();
  Services.telemetry.recordEvent("telemetry.test", "test1", "object1", "v", {
    key1: "x",
  });
  const events = Services.telemetry.snapshotBuiltinEvents(
    Ci.nsITelemetry.DATASET_RELEASE_CHANNEL_OPTIN,
    true
  );
  Assert.ok(Array.isArray(events));
  Assert.ok(
    events.some(e => e[1] == "telemetry.test" && e[2] == "test1" && e[4] == "v")
  );
  Assert.throws(
    () => Services.telemetry.recordEvent("telemetry.test", "nope", "object1"),
    /Unknown event/
  );
});

add_task(async function test_removed_data() {
  Assert.deepEqual(Services.telemetry.threadHangStats, []);
  Assert.deepEqual(Services.telemetry.chromeHangs.durations, []);
  Assert.ok("memoryMap" in Services.telemetry.lateWrites);
  Assert.ok("IceCandidatesStats" in Services.telemetry.webrtcStats);
});
