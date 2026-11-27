// nsICycleCollectorHandler is declared as in Firefox 52; noteWeakMapEntry
// lives on nsICycleCollectorHandler153, and the cycle collector logger only
// reports weak map entries to handlers that implement it.

function makeHandler(interfaces) {
  const calls = { objects: 0, weakMapEntries: 0 };
  const handler = {
    QueryInterface: ChromeUtils.generateQI(interfaces),
    noteRefCountedObject() {
      calls.objects++;
    },
    noteGCedObject() {
      calls.objects++;
    },
    noteEdge() {},
    noteWeakMapEntry() {
      calls.weakMapEntries++;
    },
    describeRoot() {},
    describeGarbage() {},
  };
  return { handler, calls };
}

function runLogger(handler) {
  let listener = Cu.createCCLogger().allTraces();
  listener.disableLog = true;
  listener.wantAfterProcessing = true;
  Cu.forceCC(listener);
  while (listener.processNext(handler)) {
    // processNext returns true while there is more data.
  }
}

function run_test() {
  Assert.equal(
    Ci.nsICycleCollectorHandler.number,
    "{7f093367-1492-4b89-87af-c01dbc831246}"
  );
  Assert.notEqual(
    Ci.nsICycleCollectorHandler153.number,
    Ci.nsICycleCollectorHandler.number
  );

  // Keep a weak map with a live entry around while the logger runs.
  const key = {};
  const map = new WeakMap([[key, {}]]);

  const handler52 = makeHandler(["nsICycleCollectorHandler"]);
  runLogger(handler52.handler);
  Assert.greater(handler52.calls.objects, 0);
  Assert.equal(handler52.calls.weakMapEntries, 0);

  const handler153 = makeHandler([
    "nsICycleCollectorHandler",
    "nsICycleCollectorHandler153",
  ]);
  Assert.ok(
    handler153.handler.QueryInterface(Ci.nsICycleCollectorHandler153)
  );
  runLogger(handler153.handler);
  Assert.greater(handler153.calls.objects, 0);
  info(`weak map entries reported: ${handler153.calls.weakMapEntries}`);

  Assert.ok(map.has(key));
}
