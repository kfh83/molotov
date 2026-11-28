/* Any copyright is dedicated to the Public Domain.
   http://creativecommons.org/publicdomain/zero/1.0/ */

"use strict";

// nsIScriptChannel is scriptable again, as Firefox 52 declared it; the later
// non-scriptable declaration (with isDocumentLoad) is nsIScriptChannel153.

add_task(function test_script_channel() {
  Assert.equal(
    Ci.nsIScriptChannel.number,
    "{33234b99-9588-4c7d-9da6-86b8b7cba565}"
  );

  const channel = NetUtil.newChannel({
    uri: "javascript:1",
    loadUsingSystemPrincipal: true,
  }).QueryInterface(Ci.nsIScriptChannel);

  Assert.equal(channel.isDocumentLoad, undefined, "153-only member");
  Assert.equal(channel.executionPolicy, Ci.nsIScriptChannel.NO_EXECUTION);
  channel.executionPolicy = Ci.nsIScriptChannel.EXECUTE_NORMAL;
  Assert.equal(channel.executionPolicy, Ci.nsIScriptChannel.EXECUTE_NORMAL);
  Assert.throws(() => (channel.executionPolicy = 3), /NS_ERROR_ILLEGAL_VALUE/);
  Assert.ok(channel.executeAsync);
  channel.executeAsync = false;
  Assert.ok(!channel.executeAsync);
});
