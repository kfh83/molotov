/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

"use strict";

// Firefox 52's nsIDroppedLinkHandler beside the later
// nsIDroppedLinkHandler153; ContentAreaDropListener answers both.

add_task(function test_iids() {
  Assert.equal(
    Ci.nsIDroppedLinkHandler.number,
    "{21b5c25a-28a9-47bd-8431-fa9116305ded}"
  );
  Assert.notEqual(
    Ci.nsIDroppedLinkHandler153.number,
    Ci.nsIDroppedLinkHandler.number
  );
});

add_task(function test_both_twins() {
  let handler = Cc["@mozilla.org/content/dropped-link-handler;1"].getService(
    Ci.nsIDroppedLinkHandler
  );
  Assert.equal(typeof handler.dropLink, "function");
  Assert.equal(typeof handler.dropLinks, "function");
  Assert.equal(typeof handler.canDropLink, "function");

  let handler153 = handler.QueryInterface(Ci.nsIDroppedLinkHandler153);
  Assert.equal(typeof handler153.dropLinks153, "function");
  Assert.equal(typeof handler153.canDropLink153, "function");
  Assert.equal(typeof handler153.queryLinks, "function");

  // Both shapes read the same data transfer.
  let browser = Services.appShell.createWindowlessBrowser(true);
  registerCleanupFunction(() => browser.close());
  let win = browser.document.defaultView;
  let dt = new win.DataTransfer();
  dt.setData("text/x-moz-url", "http://example.com/\nExample");
  let links = handler153.queryLinks(dt);
  Assert.equal(links.length, 1);
  Assert.equal(links[0].url, "http://example.com/");
  Assert.equal(links[0].name, "Example");

  // 52's nsIDOMDragEvent is builtinclass, so the event must be a real
  // DragEvent; dispatching it gives it the originalTarget the handler reads.
  let target = browser.document.createElement("div");
  browser.document.body.appendChild(target);
  let event = null;
  target.addEventListener("drop", e => (event = e));
  target.dispatchEvent(new win.DragEvent("drop", { dataTransfer: dt }));
  Assert.ok(event, "drop event dispatched");

  let name = {};
  Assert.equal(handler.dropLink(event, name), "http://example.com/");
  Assert.equal(name.value, "Example");
  let count = {};
  Assert.equal(handler.dropLinks(event, false, count).length, 1);
  Assert.equal(count.value, 1);
  Assert.equal(handler153.dropLinks153(event).length, 1);
});
