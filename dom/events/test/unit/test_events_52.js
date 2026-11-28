// Firefox 52's nsIDOMEventTarget and nsIDOM*Event interfaces are answered by
// native tear-offs whose QueryInterface forwards every other IID to the
// object, so objects passed through them keep their identity in script.

"use strict";

const els = Cc["@mozilla.org/eventlistenerservice;1"].getService(
  Ci.nsIEventListenerService
);

add_task(function test_iid() {
  Assert.equal(
    Ci.nsIDOMEventTarget.number,
    "{9a78ac3c-9507-4d00-b2d6-10b508d2ec31}"
  );
  // The event interfaces are not scriptable in 52.
  Assert.ok(!("nsIDOMEvent" in Ci));
  Assert.ok(!("nsIDOMDataTransfer" in Ci));
});

add_task(function test_target_identity() {
  const doc = new DOMParser().parseFromString("<a><b/></a>", "text/xml");
  const b = doc.documentElement.firstChild;
  // getEventTargetChainFor returns nsIDOMEventTarget tear-offs.
  const chain = els.getEventTargetChainFor(b, true);
  Assert.equal(chain[0], b);
  Assert.equal(chain[1], doc.documentElement);
  Assert.ok(chain.includes(doc));
});

add_task(function test_event_identity() {
  const doc = new DOMParser().parseFromString("<a/>", "text/xml");
  const root = doc.documentElement;
  const seen = [];
  // The 52 listener gets the event as nsIDOMEvent (an Event52 tear-off).
  const listener = event => seen.push(event);
  els.addSystemEventListener(root, "foo", listener, false);
  for (const type of ["Events", "UIEvents", "MouseEvents", "KeyboardEvent"]) {
    const event = doc.createEvent(type);
    event.initEvent("foo", true, true);
    root.dispatchEvent(event);
    Assert.equal(seen.at(-1), event, type);
    Assert.equal(seen.at(-1).target, root);
  }
  els.removeSystemEventListener(root, "foo", listener, false);
});

add_task(async function test_window_target() {
  const browser = Services.appShell.createWindowlessBrowser(false);
  const win = browser.document.defaultView;
  const chain = els.getEventTargetChainFor(browser.document.documentElement, true);
  Assert.ok(chain.includes(win));
  Assert.ok(els.hasListenersFor(win, "x") === false);
  browser.close();
});
