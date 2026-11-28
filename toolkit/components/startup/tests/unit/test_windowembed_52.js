/* Any copyright is dedicated to the Public Domain.
   http://creativecommons.org/publicdomain/zero/1.0/ */

// The window/embedding interfaces are declared as in Firefox 52; the later
// declarations live on the nsIFoo153 twins, which the same objects implement.

Cu.importGlobalProperties(["DOMParser"]);

function fresh(src) {
  // A fresh compartment gets its own wrapper, which only knows the interfaces
  // it was asked for (or its class info lists).
  let sb = Cu.Sandbox(Services.scriptSecurityManager.getSystemPrincipal(), {
    freshCompartment: true,
  });
  return Cu.evalInSandbox(
    src,
    sb,
    undefined,
    "resource://gre/modules/test_windowembed_52.js"
  );
}

add_task(function test_iids() {
  const iids = {
    nsIAppShellService: "{19266025-354c-4bb9-986b-3483b2b1cdef}",
    nsIWindowWatcher: "{641fe945-6902-4b3f-87c2-0daef32499b3}",
    nsIWindowMediator: "{df0da056-357d-427f-bafd-e6cbf19c9381}",
    nsIPromptService: "{404ebfa2-d8f4-4c94-8416-e65a55f9df5a}",
    nsIWebBrowserChrome: "{e8c414c4-dc38-4ba3-ab4e-ec4cbbe22907}",
    nsIWebBrowser: "{4052b6da-4faa-4646-b3a1-7e16a01c2dc2}",
    nsIWebBrowserPrint: "{c9a934ed-fff1-4971-bfba-6c25ad70e1e6}",
    nsIFind: "{40aba110-2a56-4678-be90-e2c17a9ae7d7}",
    nsIWebBrowserFind: "{e4920136-b3e0-49e0-b1cd-6c783d2591a8}",
    nsIWindowCreator: "{30465632-a777-44cc-90f9-8145475ef999}",
    nsIWindowProvider: "{e97a3830-15ef-499b-8372-c22d128091c1}",
    nsIXULBrowserWindow: "{a8675fa9-c8b4-4350-9803-c38f344a9e38}",
    nsIBrowserHandler: "{8d3f5a9d-118d-4548-a137-cf7718679069}",
  };
  for (let [name, iid] of Object.entries(iids)) {
    if (!(name in Ci)) {
      // nsIBrowserHandler only exists in browser builds.
      Assert.equal(name, "nsIBrowserHandler");
      continue;
    }
    Assert.equal(Ci[name].number, iid, name);
    Assert.ok(Ci[name + "153"], name + "153");
    Assert.notEqual(Ci[name + "153"].number, iid, name + "153");
  }
});

add_task(function test_constants() {
  // 153-only constants live on the twins.
  Assert.equal(Ci.nsIPromptService.MODAL_TYPE_TAB, undefined);
  Assert.equal(Ci.nsIPromptService153.MODAL_TYPE_TAB, 2);
  Assert.equal(Ci.nsIWebBrowserChrome.CHROME_FISSION_WINDOW, undefined);
  Assert.ok(Ci.nsIWebBrowserChrome153.CHROME_FISSION_WINDOW);
  // 52-only constants.
  Assert.equal(Ci.nsIWebBrowserChrome.CHROME_WITH_SIZE, 0x1000);
  Assert.equal(Ci.nsIWebBrowserChrome.STATUS_LINK, 3);
});

add_task(function test_window_watcher() {
  let ww = fresh(`Components.classes["@mozilla.org/embedcomp/window-watcher;1"]
     .getService(Components.interfaces.nsIWindowWatcher)`);
  // Class info lists both twins.
  Assert.ok("getWindowByName" in ww);
  Assert.ok("getWindowByName153" in ww);
  Assert.ok("activeWindow" in ww);
  Assert.ok(ww instanceof Ci.nsIWindowWatcher153);
  Assert.equal(ww.getWindowByName153("no-such-window"), null);
  Assert.equal(ww.getWindowByName("no-such-window", null), null);
});

add_task(function test_window_mediator() {
  let wm = fresh(`Components.classes["@mozilla.org/appshell/window-mediator;1"]
     .getService(Components.interfaces.nsIWindowMediator)`);
  Assert.ok("getZOrderDOMWindowEnumerator" in wm);
  Assert.ok(wm instanceof Ci.nsIWindowMediator153);
  Assert.equal(wm.getMostRecentWindow("no-such-type"), null);
});

add_task(function test_app_shell_service() {
  let as = fresh(`Components.classes["@mozilla.org/appshell/appShellService;1"]
     .getService(Components.interfaces.nsIAppShellService)`);
  Assert.ok("createTopLevelWindow" in as);
  Assert.ok("createTopLevelWindow153" in as);
  Assert.ok(as instanceof Ci.nsIAppShellService153);
});

add_task(function test_prompt_service() {
  let ps = fresh(`Components.classes["@mozilla.org/prompter;1"]
     .getService(Components.interfaces.nsIPromptService)`);
  Assert.ok("select" in ps);
  Assert.ok(ps instanceof Ci.nsIPromptService153);
  Assert.ok("select153" in ps);
  Assert.ok("promptPassword153" in ps);
  Assert.ok("asyncAlert" in ps);
});

// A windowless browser's initial about:blank never starts layout (no pres
// shell initialization, so no frames). Loading about:blank over it does.
async function loadLaidOutBlank(aBrowser) {
  let webProgress = aBrowser.docShell
    .QueryInterface(Ci.nsIInterfaceRequestor)
    .getInterface(Ci.nsIWebProgress);
  let listener;
  let stopped = new Promise(resolve => {
    listener = {
      QueryInterface: ChromeUtils.generateQI([
        "nsIWebProgressListener",
        "nsISupportsWeakReference",
      ]),
      onStateChange(progress, request, flags) {
        if (
          flags & Ci.nsIWebProgressListener.STATE_STOP &&
          flags & Ci.nsIWebProgressListener.STATE_IS_NETWORK
        ) {
          resolve();
        }
      },
    };
  });
  webProgress.addProgressListener(listener, Ci.nsIWebProgress.NOTIFY_STATE_ALL);
  aBrowser
    .QueryInterface(Ci.nsIWebNavigation153)
    .loadURI153(Services.io.newURI("about:blank"), {
      triggeringPrincipal: Services.scriptSecurityManager.getSystemPrincipal(),
    });
  await stopped;
  webProgress.removeProgressListener(listener);
  return aBrowser.document;
}

add_task(async function test_find() {
  let find = fresh(`Components.classes["@mozilla.org/embedcomp/rangefind;1"]
     .createInstance(Components.interfaces.nsIFind)`);
  // Class info lists both twins; 153's matchDiacritics is visible.
  Assert.ok("matchDiacritics" in find);
  Assert.ok(find instanceof Ci.nsIFind153);
  find.caseSensitive = true;
  Assert.ok(find.QueryInterface(Ci.nsIFind).caseSensitive);

  function findIn(doc) {
    let searchRange = doc.createRange();
    searchRange.selectNodeContents(doc.body);
    let start = doc.createRange();
    start.setStart(doc.body, 0);
    let end = doc.createRange();
    end.setStart(doc.body, doc.body.childNodes.length);
    return find.Find("world", searchRange, start, end);
  }

  // Like 52 (nsFind::IsVisibleNode), text without frames is never found, so
  // a document that was never laid out yields no match.
  let parsed = new DOMParser().parseFromString(
    "<p>hello world</p>",
    "text/html"
  );
  Assert.equal(findIn(parsed), null);

  let browser = Services.appShell.createWindowlessBrowser(false);
  try {
    let doc = await loadLaidOutBlank(browser);
    doc.body.textContent = "hello world";
    // Build the frames nsFind walks.
    doc.body.getBoundingClientRect();
    let found = findIn(doc);
    Assert.ok(found, "the laid-out text is found");
    Assert.equal(found.toString(), "world");
  } finally {
    browser.close();
  }
});

add_task(function test_windowless_browser_chrome_flags() {
  let browser = Services.appShell.createWindowlessBrowser(false);
  try {
    let docShell = browser.docShell;
    let chrome = docShell.treeOwner
      .QueryInterface(Ci.nsIInterfaceRequestor)
      .getInterface(Ci.nsIWebBrowserChrome);
    Assert.ok("chromeFlags" in chrome);
    Assert.ok("setStatus" in chrome);
    Assert.ok(chrome instanceof Ci.nsIWebBrowserChrome153);
  } finally {
    browser.close();
  }
});
