/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

"use strict";

// Firefox 52's nsIDocShell, nsIDocShellTreeItem, nsIWebNavigation,
// nsILoadContext, nsIRefreshURI, nsIWebPageDescriptor and
// nsIDocumentLoaderFactory beside their 153 twins.

const IIDS_52 = {
  nsIDocShell: "{049234fe-da10-478b-bc5d-bc6f9a1ba63d}",
  nsIDocShellTreeItem: "{9b7c586f-9214-480c-a2c4-49b526fff1a6}",
  nsIDocShellTreeOwner: "{0e3dc4b1-4cea-4a37-af71-79f0afd07574}",
  nsIWebNavigation: "{3ade79d4-8cb9-4952-b18d-4f9b63ca0d31}",
  nsILoadContext: "{2813a7a3-d084-4d00-acd0-f76620315c02}",
  nsIRefreshURI: "{a5e61a3c-51bd-45be-ac0c-e87b71860656}",
  nsIWebPageDescriptor: "{6f30b676-3710-4c2c-80b1-0395fb26516e}",
  nsIDocumentLoaderFactory: "{e795239e-9d3c-47c4-b063-9e600fb3b287}",
};

add_task(function test_iids() {
  for (let [name, iid] of Object.entries(IIDS_52)) {
    Assert.equal(Ci[name].number, iid, `${name} keeps its 52 IID`);
    Assert.ok(Ci[name + "153"], `${name}153 exists`);
    Assert.notEqual(Ci[name + "153"].number, iid, `${name}153 has its own IID`);
  }
});

add_task(function test_constants() {
  // 52-only constants are back; 153-only ones live on the twin.
  Assert.equal(Ci.nsIWebNavigation.LOAD_FLAGS_ALLOW_MIXED_CONTENT, 0x2000);
  Assert.equal(Ci.nsIWebNavigation.LOAD_FLAGS_FORCE_ALLOW_DATA_URI, undefined);
  Assert.equal(Ci.nsIWebNavigation153.LOAD_FLAGS_FORCE_ALLOW_DATA_URI, 0x400000);
  Assert.equal(Ci.nsIDocShell.FRAME_TYPE_REGULAR, 0);
  Assert.equal(Ci.nsIDocShell.TOUCHEVENTS_OVERRIDE_NONE, 2);
  Assert.equal(Ci.nsIWebPageDescriptor.DISPLAY_AS_SOURCE, 1);
});

add_task(async function test_windowless_docshell() {
  let browser = Services.appShell.createWindowlessBrowser(true);
  registerCleanupFunction(() => browser.close());
  let docShell = browser.docShell;

  // The docshell answers both declarations.
  let ds52 = docShell.QueryInterface(Ci.nsIDocShell);
  Assert.ok(ds52 instanceof Ci.nsIDocShell153);
  Assert.ok(docShell instanceof Ci.nsIDocShellTreeItem);
  Assert.ok(docShell instanceof Ci.nsIWebNavigation);
  Assert.ok(docShell instanceof Ci.nsILoadContext);
  Assert.ok(docShell instanceof Ci.nsIRefreshURI);
  Assert.ok(docShell instanceof Ci.nsIWebPageDescriptor);

  // 52 members.
  Assert.equal(typeof docShell.isActive, "boolean");
  Assert.equal(docShell.allowPlugins, true);
  docShell.allowPlugins = false;
  Assert.equal(docShell.allowPlugins, false);
  Assert.equal(docShell.appId, 0);
  Assert.equal(docShell.frameType, Ci.nsIDocShell.FRAME_TYPE_REGULAR);
  Assert.equal(typeof docShell.historyID, "number");
  Assert.equal(typeof docShell.historyID153, "object");
  Assert.equal(docShell.loadedTransIndex, docShell.loadedEntryIndex);
  Assert.equal(docShell.childCount, 0);
  Assert.equal(docShell.parent, null);
  // 52's getChildAt throws for an index out of range.
  Assert.throws(() => docShell.getChildAt(0), /NS_ERROR_UNEXPECTED/);
  let enumerator = docShell.getDocShellEnumerator(
    Ci.nsIDocShellTreeItem.typeAll,
    Ci.nsIDocShell.ENUMERATE_FORWARDS
  );
  let shells = [...enumerator];
  Assert.equal(shells.length, 1);
  Assert.ok(shells[0] == docShell, "the enumerator lists the docshell itself");
  Assert.equal(
    docShell.findChildWithName("nope", true, false, null, null),
    null
  );

  // 52 load context members on a fresh 52 wrapper.
  let lc = docShell.QueryInterface(Ci.nsILoadContext);
  Assert.equal(lc.nestedFrameId, 0);
  // 52 declared the method with a capital I.
  Assert.equal(lc.IsTrackingProtectionOn(), docShell.useTrackingProtection);
  Assert.equal(typeof lc.originAttributes, "object");

  // 52 nsIWebNavigation.loadURI with a string and flags starts a docshell
  // load of that URI. (A windowless browser's parent-process docshell cancels
  // the data: document load itself, for 153's loadURI as well, so only the
  // start is checked here.)
  // The docshell holds the listener weakly; it stays referenced here until
  // it is removed.
  let webProgress = docShell
    .QueryInterface(Ci.nsIInterfaceRequestor)
    .getInterface(Ci.nsIWebProgress);
  let listener;
  let started = new Promise(resolve => {
    listener = {
      QueryInterface: ChromeUtils.generateQI([
        "nsIWebProgressListener",
        "nsISupportsWeakReference",
      ]),
      onStateChange(progress, request, flags) {
        if (
          flags & Ci.nsIWebProgressListener.STATE_START &&
          flags & Ci.nsIWebProgressListener.STATE_IS_NETWORK
        ) {
          resolve(request.name);
        }
      },
    };
  });
  webProgress.addProgressListener(listener, Ci.nsIWebProgress.NOTIFY_STATE_ALL);
  docShell
    .QueryInterface(Ci.nsIWebNavigation)
    .loadURI("data:text/html,<title>52</title>", 0, null, null, null);
  Assert.stringContains(await started, "data:text/html,<title>52</title>");
  webProgress.removeProgressListener(listener);

  // The 153 twin keeps working through the same object.
  Assert.equal(typeof docShell.browsingContext, "object");
  Assert.equal(
    browser.QueryInterface(Ci.nsIWebNavigation153).currentURI.spec,
    docShell.currentURI.spec
  );
});

add_task(function test_document_loader_factory() {
  let dlf = Cc["@mozilla.org/content/document-loader-factory;1"].getService(
    Ci.nsIDocumentLoaderFactory
  );
  Assert.ok(dlf instanceof Ci.nsIDocumentLoaderFactory153);
  Assert.equal(typeof dlf.createInstance153, "function");
  Assert.equal(typeof dlf.createBlankDocument, "function");
});
