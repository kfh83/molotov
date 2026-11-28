/* Any copyright is dedicated to the Public Domain.
http://creativecommons.org/publicdomain/zero/1.0/ */

// nsICommandLine and nsICommandLineRunner are declared as in Firefox 52; the
// later declarations live on the 153 twins, which nsCommandLine implements.

"use strict";

add_task(function test_iids() {
  Assert.equal(
    Ci.nsICommandLine.number,
    "{bc3173bd-aa46-46a0-9d25-d9867a9659b6}"
  );
  Assert.equal(
    Ci.nsICommandLine153.number,
    "{8eda5fc0-1f2e-4637-8c54-cd6456cc7f86}"
  );
  Assert.equal(
    Ci.nsICommandLine.STATE_REMOTE_AUTO,
    Ci.nsICommandLine153.STATE_REMOTE_AUTO
  );
});

add_task(function test_52_command_line() {
  let cmdLine = Cu.createCommandLine(
    ["-foo", "bar"],
    null,
    Ci.nsICommandLine.STATE_REMOTE_AUTO
  );
  cmdLine.QueryInterface(Ci.nsICommandLine);
  Assert.ok("windowContext" in cmdLine);
  Assert.equal(cmdLine.windowContext, null);
  Assert.equal(cmdLine.length, 2);
  Assert.equal(cmdLine.findFlag("foo", false), 0);
  Assert.equal(cmdLine.handleFlagWithParam("foo", false), "bar");
  Assert.equal(cmdLine.length, 0);

  let cmdLine153 = cmdLine.QueryInterface(Ci.nsICommandLine153);
  Assert.equal(cmdLine153.state, Ci.nsICommandLine153.STATE_REMOTE_AUTO);
});
