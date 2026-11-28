/* Any copyright is dedicated to the Public Domain.
   http://creativecommons.org/publicdomain/zero/1.0/ */

// nsIAppStartup is declared as in Firefox 52; the later declaration lives on
// nsIAppStartup153, which the same service implements.

function freshService() {
  // A fresh compartment gets its own wrapper, which only knows the interfaces
  // it was asked for.
  let sb = Cu.Sandbox(Services.scriptSecurityManager.getSystemPrincipal(), {
    freshCompartment: true,
  });
  return Cu.evalInSandbox(
    `Components.classes["@mozilla.org/toolkit/app-startup;1"]
       .getService(Components.interfaces.nsIAppStartup)`,
    sb,
    undefined,
    "resource://gre/modules/test_nsIAppStartup_52.js"
  );
}

add_task(function test_iids_and_constants() {
  Assert.equal(
    Ci.nsIAppStartup.number,
    "{6621f6d5-6c04-4a0e-9e74-447db221484e}"
  );
  Assert.equal(
    Ci.nsIAppStartup153.number,
    "{75ebad69-956f-4cc6-9ab8-10f10ca1a898}"
  );

  Assert.equal(Ci.nsIAppStartup.eRestarti386, 0x20);
  Assert.equal(Ci.nsIAppStartup.eRestartx86_64, 0x40);
  Assert.equal(Ci.nsIAppStartup.eRestartNotSameProfile, 0x100);
  Assert.equal(Ci.nsIAppStartup.eSilently, undefined);
  Assert.equal(Ci.nsIAppStartup.SHUTDOWN_PHASE_APPSHUTDOWN, undefined);
  Assert.equal(Ci.nsIAppStartup153.eSilently, 0x100);
  Assert.equal(Ci.nsIAppStartup153.eRestartNotSameProfile, undefined);
  Assert.equal(Ci.nsIAppStartup153.SHUTDOWN_PHASE_APPSHUTDOWNCONFIRMED, 1);
  Assert.equal(Ci.nsIAppStartup.eForceQuit, Ci.nsIAppStartup153.eForceQuit);
});

add_task(function test_52_wrapper() {
  let startup = freshService();
  Assert.ok("interrupted" in startup);
  Assert.ok("quit" in startup);
  Assert.ok("createInstanceWithProfile" in startup);
  Assert.ok(!("quit153" in startup));
  Assert.ok(!("createInstanceWithProfile153" in startup));
  Assert.ok(!("attemptingQuit" in startup));
  Assert.ok(!("isInOrBeyondShutdownPhase" in startup));
  Assert.ok(!("wasSilentlyStarted" in startup));

  // 52-shaped calls.
  Assert.equal(startup.interrupted, false);
  startup.interrupted = true;
  Assert.equal(startup.interrupted, true);
  startup.interrupted = false;
  Assert.equal(startup.shuttingDown, false);
  Assert.equal(typeof startup.getStartupInfo(), "object");
});

add_task(function test_153_twin() {
  let startup153 = freshService().QueryInterface(Ci.nsIAppStartup153);
  Assert.ok("quit153" in startup153);
  Assert.equal(startup153.attemptingQuit, false);
  Assert.equal(
    startup153.isInOrBeyondShutdownPhase(
      Ci.nsIAppStartup153.SHUTDOWN_PHASE_APPSHUTDOWNCONFIRMED
    ),
    false
  );

  // Services.startup carries both twins.
  Assert.ok("interrupted" in Services.startup);
  Assert.ok("quit153" in Services.startup);
  Assert.ok("advanceShutdownPhase" in Services.startup);
});
