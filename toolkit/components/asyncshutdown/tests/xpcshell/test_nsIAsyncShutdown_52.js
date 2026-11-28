/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

// nsIAsyncShutdownClient and nsIAsyncShutdownService are declared as in
// Firefox 52; the later declarations live on the 153 twins, which the JS
// implementation in nsAsyncShutdown.sys.mjs also implements.

"use strict";

add_task(function test_iids() {
  Assert.equal(
    Ci.nsIAsyncShutdownClient.number,
    "{d2031049-b990-43a2-95be-59f8a3ca5954}"
  );
  Assert.equal(
    Ci.nsIAsyncShutdownService.number,
    "{db365c78-c860-4e64-9a63-25b73f89a016}"
  );
  Assert.equal(
    Ci.nsIAsyncShutdownClient153.number,
    "{8a8d4570-951f-4a8b-a5d8-c6ed3630434a}"
  );
  Assert.equal(
    Ci.nsIAsyncShutdownService153.number,
    "{38e0136e-ee35-4a2e-8847-80acec714ed0}"
  );
});

add_task(async function test_quitApplicationGranted() {
  let svc = Cc["@mozilla.org/async-shutdown-service;1"].getService(
    Ci.nsIAsyncShutdownService
  );
  Assert.ok(svc.QueryInterface(Ci.nsIAsyncShutdownService153));

  let client = svc.quitApplicationGranted;
  Assert.ok(client, "52 quitApplicationGranted barrier exists");
  Assert.equal(client.name, "quit-application-granted");
  Assert.ok(client.QueryInterface(Ci.nsIAsyncShutdownClient));
  Assert.ok(client.QueryInterface(Ci.nsIAsyncShutdownClient153));
  Assert.equal(client.isClosed, false);
  Assert.notEqual(client, svc.appShutdownConfirmed);

  // 52-shaped use: a blocker that lifts itself when the phase runs.
  let blocked = false;
  let blocker = {
    name: "test_nsIAsyncShutdown_52 blocker",
    state: null,
    blockShutdown(aBarrierClient) {
      blocked = true;
      aBarrierClient.removeBlocker(blocker);
    },
    QueryInterface: ChromeUtils.generateQI(["nsIAsyncShutdownBlocker"]),
  };
  client.addBlocker(blocker, "test_nsIAsyncShutdown_52.js", 0, "");
  client.jsclient._trigger();
  Assert.ok(blocked, "blocker ran when quit-application-granted fired");
  client.jsclient._reset();
});

add_task(function test_barrier_client() {
  let svc = Cc["@mozilla.org/async-shutdown-service;1"].getService(
    Ci.nsIAsyncShutdownService
  );
  let client = svc.makeBarrier("test_nsIAsyncShutdown_52").client;
  Assert.ok(client.QueryInterface(Ci.nsIAsyncShutdownClient));
  Assert.ok(client.QueryInterface(Ci.nsIAsyncShutdownClient153));
});
