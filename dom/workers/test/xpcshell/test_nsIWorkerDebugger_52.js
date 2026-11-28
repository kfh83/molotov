/* Any copyright is dedicated to the Public Domain.
   http://creativecommons.org/publicdomain/zero/1.0/ */

// nsIWorkerDebugger and nsIWorkerDebuggerListener are declared as in
// Firefox 52; later additions live on nsIWorkerDebugger153 and
// nsIWorkerDebuggerListener153. Debuggers implement both twins and list both
// in their class info.

var WORKER_SOURCE_URI = "chrome://workers/content/worker.js";
do_load_manifest("data/chrome.manifest");

add_task(async function test_worker_debugger_52() {
  Assert.equal(
    Ci.nsIWorkerDebugger.number,
    "{22f93aa3-8a05-46be-87e0-fa93bf8a8eff}"
  );
  Assert.equal(
    Ci.nsIWorkerDebuggerListener.number,
    "{9cf3b48e-361d-486a-8917-55cf8d00bb41}"
  );
  Assert.notEqual(Ci.nsIWorkerDebugger153.number, Ci.nsIWorkerDebugger.number);
  Assert.notEqual(
    Ci.nsIWorkerDebuggerListener153.number,
    Ci.nsIWorkerDebuggerListener.number
  );

  const wdm = Cc["@mozilla.org/dom/workers/workerdebuggermanager;1"].getService(
    Ci.nsIWorkerDebuggerManager
  );
  const registered = new Promise(resolve => {
    const managerListener = {
      QueryInterface: ChromeUtils.generateQI(["nsIWorkerDebuggerManagerListener"]),
      onRegister(dbg) {
        wdm.removeListener(managerListener);
        resolve(dbg);
      },
      onUnregister() {},
    };
    wdm.addListener(managerListener);
  });

  const worker = new ChromeWorker(WORKER_SOURCE_URI);
  const dbg = await registered;

  Assert.ok(dbg instanceof Ci.nsIWorkerDebugger);
  Assert.ok(dbg instanceof Ci.nsIWorkerDebugger153);
  Assert.equal(dbg.type, Ci.nsIWorkerDebugger.TYPE_DEDICATED);
  Assert.ok(!dbg.isRemote);
  Assert.equal(typeof dbg.id, "string");
  Assert.equal(typeof dbg.addListener153, "function");

  let closed52 = false;
  let closed153 = false;
  const listener52 = {
    QueryInterface: ChromeUtils.generateQI(["nsIWorkerDebuggerListener"]),
    onClose() {
      closed52 = true;
    },
    onError() {},
    onMessage() {},
  };
  const listener153 = {
    QueryInterface: ChromeUtils.generateQI(["nsIWorkerDebuggerListener153"]),
    onClose() {
      closed153 = true;
    },
    onError() {},
    onMessage() {},
  };
  dbg.addListener(listener52);
  dbg.addListener153(listener153);

  const unregistered = new Promise(resolve => {
    const managerListener = {
      QueryInterface: ChromeUtils.generateQI(["nsIWorkerDebuggerManagerListener"]),
      onRegister() {},
      onUnregister() {
        wdm.removeListener(managerListener);
        resolve();
      },
    };
    wdm.addListener(managerListener);
  });
  worker.terminate();
  await unregistered;

  Assert.ok(closed52, "52 listener heard the close");
  Assert.ok(closed153, "153 listener heard the close");
});
