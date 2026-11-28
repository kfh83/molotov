// nsIEventListenerService, nsIEventListenerInfo and nsIEventListenerChange are
// declared as in Firefox 52. The later declarations are nsIEventListenerService153
// (getListenerInfoFor153, hasListenersFor153, addListenerForAllEvents153 and
// removeListenerForAllEvents153 in script), nsIEventListenerInfo153 (adds
// `enabled`) and nsIEventListenerChange153 (target153 and the native count of
// accessibility-relevant changes).

"use strict";

function freshWrapperHas(names) {
  const sb = Cu.Sandbox(Services.scriptSecurityManager.getSystemPrincipal(), {
    freshCompartment: true,
  });
  sb.names = names;
  return Cu.evalInSandbox(
    `const els = Components.classes["@mozilla.org/eventlistenerservice;1"]
       .getService(Components.interfaces.nsIEventListenerService);
     names.map(n => n in els);`,
    sb,
    undefined,
    "resource://gre/modules/test_nsIEventListenerService_52.js"
  );
}

function getService52() {
  return Cc["@mozilla.org/eventlistenerservice;1"].getService(
    Ci.nsIEventListenerService
  );
}

function makeTree() {
  const doc = new DOMParser().parseFromString(
    "<root><child/></root>",
    "text/xml"
  );
  return { doc, root: doc.documentElement, child: doc.documentElement.firstChild };
}

function fire(target, type) {
  const event = target.ownerDocument.createEvent("Events");
  event.initEvent(type, true, true);
  target.dispatchEvent(event);
}

add_task(function test_iids() {
  Assert.equal(
    Ci.nsIEventListenerService.number,
    "{77aab5f7-213d-4db4-9f22-e46dfb774f15}"
  );
  Assert.equal(
    Ci.nsIEventListenerInfo.number,
    "{11ba5fd7-8db2-4b1a-9f67-342cfa11afad}"
  );
  Assert.equal(
    Ci.nsIEventListenerChange.number,
    "{07222b02-da12-4cf4-b2f7-761da007a8d8}"
  );
  Assert.equal(
    Ci.nsIListenerChangeListener.number,
    "{aa7c95f6-d3b5-44b3-9597-1d9f19b9c5f2}"
  );
  for (const name of [
    "nsIEventListenerService",
    "nsIEventListenerInfo",
    "nsIEventListenerChange",
  ]) {
    Assert.ok(Ci[name + "153"], name + "153 exists");
    Assert.notEqual(Ci[name + "153"].number, Ci[name].number);
  }
});

add_task(function test_fresh_wrapper_members() {
  const names = [
    "getEventTargetChainFor",
    "addSystemEventListener",
    "removeSystemEventListener",
    "getListenerInfoFor",
    "hasListenersFor",
    "addListenerForAllEvents",
    "getListenerInfoFor153",
    "hasListenersFor153",
    "addListenerForAllEvents153",
    "removeListenerForAllEvents153",
  ];
  Assert.deepEqual(freshWrapperHas(names), [
    true,
    true,
    true,
    true,
    true,
    true,
    false,
    false,
    false,
    false,
  ]);
});

add_task(function test_52_members() {
  const els = getService52();
  const { root, child } = makeTree();

  const chain = els.getEventTargetChainFor(child, false);
  Assert.ok(chain.length >= 3);
  Assert.equal(chain[0], child);
  Assert.equal(chain[1], root);

  let calls = 0;
  const listener = () => calls++;
  Assert.ok(!els.hasListenersFor(root, "foo"));
  els.addSystemEventListener(root, "foo", listener, false);
  Assert.ok(els.hasListenersFor(root, "foo"));
  fire(child, "foo");
  Assert.equal(calls, 1);

  const infos = els.getListenerInfoFor(root);
  Assert.equal(infos.length, 1);
  Assert.ok(infos[0] instanceof Ci.nsIEventListenerInfo);
  Assert.ok(!("enabled" in infos[0]));
  Assert.equal(infos[0].listenerObject, listener);

  els.removeSystemEventListener(root, "foo", listener, false);
  Assert.ok(!els.hasListenersFor(root, "foo"));
  fire(child, "foo");
  Assert.equal(calls, 1);

  const all = [];
  const allListener = event => all.push(event.type);
  els.addListenerForAllEvents(root, allListener, false, true);
  fire(child, "a");
  fire(child, "b");
  Assert.deepEqual(all, ["a", "b"]);
  els.removeListenerForAllEvents(root, allListener, false);
  fire(child, "c");
  Assert.deepEqual(all, ["a", "b"]);
});

add_task(function test_153_members() {
  const els = getService52().QueryInterface(Ci.nsIEventListenerService153);
  const { root, child } = makeTree();

  const all = [];
  const allListener = event => all.push(event.type);
  els.addListenerForAllEvents153(root, allListener, false, true);
  fire(child, "x");
  Assert.deepEqual(all, ["x"]);

  const infos = els.getListenerInfoFor153(root);
  Assert.equal(infos.length, 1);
  Assert.equal(infos[0].type, null);
  Assert.equal(infos[0].listenerObject, allListener);
  Assert.ok(infos[0].enabled);
  infos[0].enabled = false;
  fire(child, "y");
  Assert.deepEqual(all, ["x"]);
  infos[0].enabled = true;

  els.removeListenerForAllEvents153(root, allListener, false);
  fire(child, "z");
  Assert.deepEqual(all, ["x"]);

  root.addEventListener("click", () => {});
  Assert.ok(els.hasListenersFor153(root, "click"));
});

add_task(async function test_listener_changes() {
  const els = getService52();
  const { root } = makeTree();

  const changes = new Promise(resolve => {
    const changeListener = array => {
      els.removeListenerChangeListener(changeListener);
      resolve(array);
    };
    els.addListenerChangeListener(changeListener);
  });
  root.addEventListener("click", () => {});
  const array = await changes;

  const change = array.queryElementAt(0, Ci.nsIEventListenerChange);
  Assert.equal(change.target, root);
  const names = change.changedListenerNames;
  Assert.equal(names.length, 1);
  Assert.equal(
    names.queryElementAt(0, Ci.nsISupportsString).data,
    "onclick"
  );

  const change153 = change.QueryInterface(Ci.nsIEventListenerChange153);
  Assert.equal(change153.target153, root);
});
