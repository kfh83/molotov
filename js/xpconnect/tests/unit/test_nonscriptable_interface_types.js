/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

// Firefox 52 scriptable members take non-scriptable interface types, like
// nsIDOMEventListener.handleEvent(in nsIDOMEvent). XPConnect passes DOM
// objects under such types as their reflectors, and Components.interfaces
// leaves the non-scriptable interfaces out, as Firefox 52 did.

add_task(function test_components_interfaces_skips_nonscriptable() {
  Assert.equal(Ci.nsIDOMEvent, undefined);
  Assert.ok(!("nsIDOMEvent" in Ci));
  const names = Object.keys(Ci);
  Assert.ok(!names.includes("nsIDOMEvent"));
  Assert.ok(names.includes("nsIDOMEventListener"));
});

add_task(function test_dom_event_reaches_js_listener() {
  const doc = new DOMParser().parseFromString("<p>x</p>", "text/html");
  const target = doc.body;
  const els = Cc["@mozilla.org/eventlistenerservice;1"].getService(
    Ci.nsIEventListenerService
  );

  // Native code calls handleEvent(in nsIDOMEvent) on these XPCWrappedJS
  // nsIDOMEventListeners: the event must arrive as its own reflector.
  const received = [];
  const fnListener = event => received.push(["function", event]);
  const objListener = { handleEvent: event => received.push(["object", event]) };
  els.addListenerForAllEvents(target, fnListener, false, true, false);
  els.addListenerForAllEvents(target, objListener, false, true, false);

  const event = doc.createEvent("Event");
  event.initEvent("molotov-nonscriptable", true, true);
  target.dispatchEvent(event);

  Assert.deepEqual(
    received.map(([kind]) => kind),
    ["function", "object"]
  );
  for (const [kind, got] of received) {
    Assert.strictEqual(got, event, `${kind} listener got the event reflector`);
    Assert.equal(got.type, "molotov-nonscriptable");
  }

  els.removeListenerForAllEvents(target, fnListener, false, false);
  els.removeListenerForAllEvents(target, objListener, false, false);
  received.length = 0;
  target.dispatchEvent(event);
  Assert.equal(received.length, 0);
});
