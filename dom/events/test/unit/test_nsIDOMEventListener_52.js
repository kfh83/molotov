// nsIDOMEventListener is declared as in Firefox 52: a scriptable [function]
// callback whose handleEvent takes an nsIDOMEvent. The event listener manager
// keeps native listeners as the non-scriptable nsIDOMEventListener153; 52
// listeners reach it through a native adapter (EventListener52Adapter).

"use strict";

const els = Cc["@mozilla.org/eventlistenerservice;1"].getService(
  Ci.nsIEventListenerService
);

function makeTarget() {
  const doc = new DOMParser().parseFromString("<root/>", "text/xml");
  return { doc, root: doc.documentElement };
}

function fire(target, type) {
  const event = target.ownerDocument.createEvent("Events");
  event.initEvent(type, true, true);
  target.dispatchEvent(event);
  return event;
}

add_task(function test_iid() {
  Assert.equal(
    Ci.nsIDOMEventListener.number,
    "{df31c120-ded6-11d1-bd85-00805f8ae3f4}"
  );
  // The 153 declaration is not scriptable.
  Assert.ok(!("nsIDOMEventListener153" in Ci));
});

add_task(function test_function_listener() {
  const { root } = makeTarget();
  const seen = [];
  const listener = event => seen.push(event);

  els.addSystemEventListener(root, "foo", listener, false);
  const event = fire(root, "foo");
  Assert.equal(seen.length, 1);
  Assert.equal(seen[0], event);
  Assert.equal(seen[0].type, "foo");

  // Adding the same function again reuses its registration.
  els.addSystemEventListener(root, "foo", listener, false);
  fire(root, "foo");
  Assert.equal(seen.length, 2);

  els.removeSystemEventListener(root, "foo", listener, false);
  fire(root, "foo");
  Assert.equal(seen.length, 2);
});

add_task(function test_object_listener() {
  const { root } = makeTarget();
  let calls = 0;
  const listener = {
    QueryInterface: ChromeUtils.generateQI(["nsIDOMEventListener"]),
    handleEvent(event) {
      Assert.equal(event.type, "bar");
      calls++;
    },
  };

  els.addSystemEventListener(root, "bar", listener, true);
  fire(root, "bar");
  Assert.equal(calls, 1);
  els.removeSystemEventListener(root, "bar", listener, true);
  fire(root, "bar");
  Assert.equal(calls, 1);
});

add_task(function test_listener_object_reported() {
  const { root } = makeTarget();
  const listener = () => {};
  els.addSystemEventListener(root, "baz", listener, false);
  const infos = els.getListenerInfoFor(root);
  Assert.equal(infos.length, 1);
  Assert.equal(infos[0].type, "baz");
  Assert.ok(infos[0].inSystemEventGroup);
  Assert.equal(infos[0].listenerObject, listener);
  els.removeSystemEventListener(root, "baz", listener, false);
  Assert.equal(els.getListenerInfoFor(root).length, 0);
});
