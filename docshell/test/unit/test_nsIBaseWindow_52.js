/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

"use strict";

// Firefox 52's nsIBaseWindow beside its 153 twin. 153 adds no scriptable
// member (setDimensions/getDimensions are noscript).

add_task(function test_iids() {
  Assert.equal(
    Ci.nsIBaseWindow.number,
    "{ca635529-a977-4552-9b8a-66187e54d882}",
    "nsIBaseWindow keeps its 52 IID"
  );
  Assert.ok(Ci.nsIBaseWindow153, "nsIBaseWindow153 exists");
  Assert.notEqual(Ci.nsIBaseWindow153.number, Ci.nsIBaseWindow.number);
  Assert.equal(Ci.nsIBaseWindow.eRepaint, 1);
  Assert.equal(Ci.nsIBaseWindow.eDelayResize, 2);
});

add_task(function test_windowless_docshell() {
  let browser = Services.appShell.createWindowlessBrowser(true);
  registerCleanupFunction(() => browser.close());

  let win = browser.docShell.QueryInterface(Ci.nsIBaseWindow);
  Assert.ok(win instanceof Ci.nsIBaseWindow153, "docshell answers both");

  // 52-only members.
  for (let name of [
    "create",
    "repaint",
    "setFocus",
    "unscaledDevicePixelsPerCSSPixel",
  ]) {
    Assert.ok(name in win, `52 member ${name} present`);
  }
  let scale = win.unscaledDevicePixelsPerCSSPixel;
  Assert.equal(typeof scale, "number");
  Assert.greater(scale, 0);
  Assert.equal(typeof win.devicePixelsPerDesktopPixel, "number");

  // 52-shaped calls.
  win.setFocus();
  win.create();
  win.title = "molotov";
  Assert.equal(win.title, "molotov");

  let win153 = win.QueryInterface(Ci.nsIBaseWindow153);
  Assert.equal(win153.title, "molotov");
  Assert.equal(typeof win153.visibility, "boolean");
});
