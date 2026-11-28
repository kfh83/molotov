/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

"use strict";

// Firefox 52's nsIFocusManager beside the later nsIFocusManager153.

add_task(function test_iids() {
  Assert.equal(
    Ci.nsIFocusManager.number,
    "{86e1f1e1-365d-493b-b52a-a649f3f311dc}"
  );
  Assert.notEqual(Ci.nsIFocusManager153.number, Ci.nsIFocusManager.number);
});

add_task(function test_constants() {
  // 52 values.
  Assert.equal(Ci.nsIFocusManager.FLAG_SHOWRING, 0x100000);
  Assert.equal(Ci.nsIFocusManager.FLAG_BYTOUCH, 0x200000);
  Assert.equal(Ci.nsIFocusManager.FLAG_BYMOUSE, 0x1000);
  // 153 values.
  Assert.equal(Ci.nsIFocusManager153.FLAG_SHOWRING, 1 << 16);
  Assert.equal(Ci.nsIFocusManager153.FLAG_BYTOUCH, 1 << 17);
  // 153-only constants stay off the 52 interface.
  for (let name of [
    "FLAG_NOSHOWRING",
    "FLAG_BYJS",
    "FLAG_BYLONGPRESS",
    "FLAG_NONSYSTEMCALLER",
    "METHOD_MASK",
    "METHODANDRING_MASK",
  ]) {
    Assert.ok(!(name in Ci.nsIFocusManager), name + " is 153-only");
    Assert.ok(name in Ci.nsIFocusManager153, name + " is on the 153 twin");
  }
});

add_task(function test_members() {
  let fm = Cc["@mozilla.org/focus-manager;1"].getService();
  let fm52 = fm.QueryInterface(Ci.nsIFocusManager);
  Assert.ok(fm52.QueryInterface(Ci.nsIFocusManager153));
  // 52 members.
  Assert.equal(typeof fm52.setFocus, "function");
  Assert.equal(typeof fm52.getLastFocusMethod, "function");
  // 153 members, renamed where 52 has a different member.
  for (let name of [
    "focusedElement153",
    "setFocus153",
    "moveFocus153",
    "getFocusedElementForWindow153",
    "elementIsFocusable153",
    "getLastFocusMethod153",
  ]) {
    Assert.ok(name in fm, name + " is reachable");
  }
  Assert.equal(fm52.focusedElement, null);
  Assert.equal(fm.focusedElement153, null);
  Assert.equal(fm52.getLastFocusMethod(null), 0);
  Assert.equal(fm.getLastFocusMethod153(null), 0);
  Assert.strictEqual(Services.focus, Services.focus);
  Assert.ok("activeBrowsingContext" in Services.focus);
  Assert.ok("setFocus" in Services.focus);
});
