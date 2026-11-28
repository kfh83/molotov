/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

"use strict";

// Firefox 52's nsIDOMWindowUtils and nsITranslationNodeList beside the later
// nsIDOMWindowUtils153.

function withWindow(aTest) {
  let browser = Services.appShell.createWindowlessBrowser(true);
  try {
    let win = browser.document.defaultView;
    aTest(win);
  } finally {
    browser.close();
  }
}

add_task(function test_iids() {
  Assert.equal(
    Ci.nsIDOMWindowUtils.number,
    "{c471d440-004b-4c50-a6f2-747db5f443b6}"
  );
  Assert.equal(
    Ci.nsITranslationNodeList.number,
    "{c694e359-7227-4392-a138-33c0cc1f15a6}"
  );
  Assert.notEqual(
    Ci.nsIDOMWindowUtils153.number,
    Ci.nsIDOMWindowUtils.number
  );
});

add_task(function test_constants() {
  // 52-only constants.
  Assert.equal(Ci.nsIDOMWindowUtils.MODIFIER_OS, 0x1000);
  Assert.equal(Ci.nsIDOMWindowUtils.KEY_FLAG_PREVENT_DEFAULT, 0x0001);
  Assert.equal(Ci.nsIDOMWindowUtils.MOUSE_BUTTONS_NOT_SPECIFIED, -1);
  Assert.equal(Ci.nsIDOMWindowUtils153.MODIFIER_OS, undefined);
  // 153-only constants.
  Assert.equal(Ci.nsIDOMWindowUtils.NATIVE_MODIFIER_CAPS_LOCK, undefined);
  Assert.equal(Ci.nsIDOMWindowUtils153.NATIVE_MODIFIER_CAPS_LOCK, 0x1);
  // Shared constants keep their value.
  Assert.equal(
    Ci.nsIDOMWindowUtils.MODIFIER_SHIFT,
    Ci.nsIDOMWindowUtils153.MODIFIER_SHIFT
  );
});

add_task(function test_get_interface_and_members() {
  withWindow(win => {
    // 52's chrome-only Window.getInterface.
    let utils52 = win.getInterface(Ci.nsIDOMWindowUtils);
    Assert.ok(utils52 instanceof Ci.nsIDOMWindowUtils);
    Assert.ok(utils52 instanceof Ci.nsIDOMWindowUtils153);
    Assert.equal(win.windowUtils, utils52, "one object serves both twins");

    // 52 members and their renamed 153 twins.
    Assert.equal(typeof utils52.sendMouseEvent, "function");
    Assert.equal(typeof utils52.getTranslationNodes, "function");
    Assert.equal(typeof utils52.getResolution, "function");
    Assert.equal(typeof utils52.getResolution153, "function");

    let out = {};
    utils52.getResolution(out);
    Assert.equal(out.value, utils52.getResolution153());

    Assert.equal(utils52.outerWindowID, win.docShell.outerWindowID);
    Assert.equal(
      utils52.currentInnerWindowID,
      win.windowGlobalChild.innerWindowId
    );

    let p = win.document.createElement("p");
    p.textContent = "Some translatable text.";
    win.document.body.appendChild(p);
    let list = utils52.getTranslationNodes(win.document.body);
    Assert.ok(list instanceof Ci.nsITranslationNodeList);
    Assert.equal(list.length, 1);
    Assert.equal(list.item(0), p);
    Assert.ok(list.isTranslationRootAtIndex(0));

    let el = utils52.elementFromPoint(0, 0, false, true);
    let el153 = utils52.elementFromPoint153(0, 0, false, true);
    Assert.equal(el, el153);
  });
});
