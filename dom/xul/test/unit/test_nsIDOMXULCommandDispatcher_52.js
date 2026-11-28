/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

"use strict";

// The 52 XUL control interfaces are back with their 52 IIDs; the later
// declarations live beside them as nsIDOMXUL*153.

const IIDS_52 = {
  nsIDOMXULButtonElement: "{d56f1f8f-fc4e-4650-9a85-25108bbd1980}",
  nsIDOMXULCommandDispatcher: "{a9fa9fd3-8d62-4f94-9ed8-3ea9c3cf0773}",
  nsIDOMXULContainerItemElement: "{800a68c7-b854-4597-a436-3055ce5c5c96}",
  nsIDOMXULContainerElement: "{b2bc96b8-31fc-42f4-937a-bd27291af40b}",
  nsIDOMXULControlElement: "{ea7f92d0-b379-4107-91b4-1e69bdd771e3}",
  nsIDOMXULLabeledControlElement: "{c58a159f-e27d-40c8-865a-d4dcfd928f62}",
  nsIDOMXULMenuListElement: "{36c16a17-c0e9-4b35-951b-81a147314ef1}",
  nsIDOMXULMultiSelectControlElement: "{40654a10-8204-4f06-9f21-7baa31c7b1dd}",
  nsIDOMXULRelatedElement: "{9fbac05a-fb27-470d-8e5f-028b2dc54ad0}",
  nsIDOMXULSelectControlElement: "{9bf188a7-d6f9-431b-b5c7-118013998e8b}",
  nsIDOMXULSelectControlItemElement: "{5c6be58f-17df-4750-88a5-4a59ac28adc9}",
};

add_task(function test_iids() {
  for (let [name, iid] of Object.entries(IIDS_52)) {
    Assert.equal(Ci[name].number, iid, `${name} has its 52 IID`);
    if (name == "nsIDOMXULLabeledControlElement") {
      continue;
    }
    let later = Ci[name + "153"];
    Assert.ok(later, `${name}153 exists`);
    Assert.notEqual(later.number, iid, `${name}153 has its own IID`);
  }
  Assert.equal(
    Ci.nsIDOMXULButtonElement.CHECKSTATE_MIXED,
    2,
    "52 button constants"
  );
  Assert.equal(
    Ci.nsIDOMXULButtonElement153.CHECKSTATE_MIXED,
    undefined,
    "153 button has no checkState constants"
  );
});

// DOMParser documents get a null principal (52 did the same), so the chrome
// document comes from a chrome windowless browser.
function withChromeDocument(aTest) {
  let browser = Services.appShell.createWindowlessBrowser(true);
  try {
    let doc = browser.document;
    Assert.ok(doc.nodePrincipal.isSystemPrincipal, "chrome document");
    let updater = doc.createXULElement("box");
    updater.id = "updater";
    doc.documentElement.appendChild(updater);
    aTest(doc);
  } finally {
    browser.close();
  }
}

add_task(function test_command_dispatcher() {
  withChromeDocument(doc => {
    let dispatcher = doc.commandDispatcher;
    Assert.ok(dispatcher, "chrome documents have a command dispatcher");
    Assert.ok(dispatcher instanceof Ci.nsIDOMXULCommandDispatcher);
    Assert.ok(dispatcher instanceof Ci.nsIDOMXULCommandDispatcher153);

    // 52-only member.
    Assert.equal(dispatcher.suppressFocusScroll, false);
    dispatcher.suppressFocusScroll = true;
    Assert.equal(dispatcher.suppressFocusScroll, false, "52 ignores the setter");

    // 153 members under their renamed JS names.
    Assert.equal(dispatcher.focusedElement153, null, "nothing focused");
    let updater = doc.getElementById("updater");
    dispatcher.addCommandUpdater153(updater, "*", "*");
    dispatcher.lock();
    dispatcher.updateCommands("focus");
    dispatcher.unlock();
    dispatcher.removeCommandUpdater153(updater);
  });
});
