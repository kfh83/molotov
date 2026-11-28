/* Any copyright is dedicated to the Public Domain.
   http://creativecommons.org/publicdomain/zero/1.0/ */

"use strict";

// nsICommandController and nsICommandParams come back as Firefox 52 declared
// them; the later declarations are the 153 twins.

add_task(function test_iids() {
  Assert.equal(
    Ci.nsICommandController.number,
    "{eec0b435-7f53-44fe-b00a-cf3eed65c01a}"
  );
  Assert.equal(
    Ci.nsICommandParams.number,
    "{b1fdf3c4-74e3-4f7d-a14d-2b76bcf53482}"
  );
  Assert.notEqual(Ci.nsICommandController153.number, Ci.nsICommandController.number);
  Assert.notEqual(Ci.nsICommandParams153.number, Ci.nsICommandParams.number);
});

add_task(function test_command_params() {
  // 52 contract, restored.
  const params = Cc["@mozilla.org/embedcomp/command-params;1"].createInstance(
    Ci.nsICommandParams
  );
  Assert.equal(params.getCStringValue153, undefined, "fresh 52 wrapper");
  params.setCStringValue("a", "fifty-two");
  Assert.equal(params.getCStringValue("a"), "fifty-two");

  const params153 = params.QueryInterface(Ci.nsICommandParams153);
  Assert.equal(params153.getCStringValue153("a"), "fifty-two");
  params153.setCStringValue153("b", "one-five-three");
  Assert.equal(params.getCStringValue("b"), "one-five-three");
  Assert.equal(
    params.getValueType("b"),
    Ci.nsICommandParams.eStringType
  );
});

add_task(function test_command_controller() {
  const browser = Services.appShell.createWindowlessBrowser(true);
  const controller = browser.document.defaultView.controllers
    .getControllerAt(0)
    .QueryInterface(Ci.nsICommandController);
  Assert.equal(controller.getSupportedCommands153, undefined, "52 wrapper");

  const out = {};
  const commands52 = controller.getSupportedCommands(out);
  Assert.equal(out.value, commands52.length);
  Assert.ok(commands52.length > 0);

  const commands153 = controller
    .QueryInterface(Ci.nsICommandController153)
    .getSupportedCommands153();
  Assert.deepEqual(commands153, commands52);
  browser.close();
});
