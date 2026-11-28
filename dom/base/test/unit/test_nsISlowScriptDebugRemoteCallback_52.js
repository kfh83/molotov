/* Any copyright is dedicated to the Public Domain.
   http://creativecommons.org/publicdomain/zero/1.0/ */

"use strict";

// nsISlowScriptDebugRemoteCallback takes an nsIDOMEventTarget, as Firefox 52
// declared it; the later declaration is nsISlowScriptDebugRemoteCallback153.

add_task(function test_remote_callback() {
  Assert.equal(
    Ci.nsISlowScriptDebugRemoteCallback.number,
    "{dbee14b0-8fa0-11e4-b4a9-0800200c9a66}"
  );
  Assert.ok(Ci.nsISlowScriptDebugRemoteCallback153);
  Assert.notEqual(
    Ci.nsISlowScriptDebugRemoteCallback153.number,
    Ci.nsISlowScriptDebugRemoteCallback.number
  );

  const svc = Cc["@mozilla.org/dom/slow-script-debug;1"].getService(
    Ci.nsISlowScriptDebug
  );
  let called = null;
  const handler = (browser, callback) => {
    called = { browser, callback };
  };
  svc.remoteActivationHandler = handler;
  // The JS service stores the XPConnect wrapper of the function, as 52's did;
  // reading it back yields that wrapper, called through the interface method.
  const stored = svc.remoteActivationHandler;
  Assert.ok(stored instanceof Ci.nsISlowScriptDebugRemoteCallback);
  stored.handleSlowScriptDebug(null, null);
  Assert.ok(called, "handler round-trips through the 52 attribute");
  svc.remoteActivationHandler = null;
});
