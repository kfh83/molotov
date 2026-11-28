/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

"use strict";

// 52's xpfe interfaces come back with their 52 IIDs.

const IIDS_52 = {
  nsIXULWindow: "{d6d7a014-e28d-4c9d-8727-1cf6d870619b}",
  nsIWindowMediator_44: "{b9ed4063-39a2-4302-8e5c-7287eef021fe}",
  nsIPopupWindowManager: "{66386aa9-2088-4bae-82c7-9f58bc02be64}",
  nsIHTTPIndex: "{6f2bdbd0-58c3-11d3-be36-00104bde6048}",
  nsIWindowDataSource: "{3722a5b9-5323-4ed0-bb1a-8299f27a4e89}",
};

add_task(function test_iids() {
  for (let [name, iid] of Object.entries(IIDS_52)) {
    Assert.ok(Ci[name], `${name} exists`);
    Assert.equal(Ci[name].number, iid, `${name} has its 52 IID`);
  }
  Assert.notEqual(Ci.nsIAppWindow.number, IIDS_52.nsIXULWindow);
  Assert.equal(Ci.nsIXULWindow.lowestZ, 0);
  Assert.equal(Ci.nsIXULWindow.normalZ, 5);
  Assert.equal(Ci.nsIXULWindow.highestZ, 9);
  Assert.equal(Ci.nsIPopupWindowManager.ALLOW_POPUP, 1);
  Assert.equal(Ci.nsIPopupWindowManager.DENY_POPUP, 2);
  Assert.equal(Ci.nsIPopupWindowManager.ALLOW_POPUP_WITH_PREJUDICE, 3);
});

add_task(function test_window_mediator_44() {
  let wm = Cc["@mozilla.org/appshell/window-mediator;1"].getService(
    Ci.nsIWindowMediator_44
  );
  Assert.ok(wm instanceof Ci.nsIWindowMediator);
  Assert.equal(typeof wm.getMostRecentNonPBWindow, "function");
  Assert.equal(typeof wm.getXULWindowEnumerator, "function");
  Assert.equal(wm.getMostRecentNonPBWindow("navigator:none"), null);
});

add_task(function test_popup_window_manager() {
  const PREF = "dom.disable_open_during_load";
  let pm = Cc["@mozilla.org/PopupWindowManager;1"].getService(
    Ci.nsIPopupWindowManager
  );
  let principal =
    Services.scriptSecurityManager.createContentPrincipalFromOrigin(
      "http://popup.example.com"
    );
  let other = Services.scriptSecurityManager.createContentPrincipalFromOrigin(
    "http://other.example.com"
  );

  Services.prefs.setBoolPref(PREF, true);
  Assert.equal(pm.testPermission(other), Ci.nsIPopupWindowManager.DENY_POPUP);
  Services.prefs.setBoolPref(PREF, false);
  Assert.equal(pm.testPermission(other), Ci.nsIPopupWindowManager.ALLOW_POPUP);

  Services.prefs.setBoolPref(PREF, true);
  Services.perms.addFromPrincipal(
    principal,
    "popup",
    Services.perms.ALLOW_ACTION
  );
  Assert.equal(
    pm.testPermission(principal),
    Ci.nsIPopupWindowManager.ALLOW_POPUP
  );
  Services.prefs.setBoolPref(PREF, false);
  Services.perms.addFromPrincipal(
    principal,
    "popup",
    Services.perms.DENY_ACTION
  );
  Assert.equal(pm.testPermission(principal), Ci.nsIPopupWindowManager.DENY_POPUP);

  Services.perms.removeAll();
  Services.prefs.clearUserPref(PREF);
});

add_task(function test_xul_window() {
  let appShell = Cc["@mozilla.org/appshell/appShellService;1"].getService(
    Ci.nsIAppShellService
  );
  let xulWin;
  try {
    xulWin = appShell.createTopLevelWindow(
      null,
      Services.io.newURI("about:blank"),
      Ci.nsIWebBrowserChrome.CHROME_ALL | Ci.nsIWebBrowserChrome.CHROME_OPENAS_CHROME,
      100,
      100,
      null,
      null
    );
  } catch (e) {
    info(`No top-level window in this environment: ${e}`);
    return;
  }
  try {
    Assert.ok(xulWin instanceof Ci.nsIXULWindow);
    Assert.ok(xulWin instanceof Ci.nsIAppWindow);
    for (let name of [
      "docShell",
      "primaryContentShell",
      "primaryTabParent",
      "zLevel",
      "contextFlags",
      "chromeFlags",
      "XULBrowserWindow",
    ]) {
      Assert.ok(name in xulWin, `52 member ${name}`);
    }
    for (let name of [
      "getContentShellById",
      "addChildWindow",
      "removeChildWindow",
      "tabParentAdded",
      "tabParentRemoved",
      "center",
      "showModal",
      "createNewWindow",
    ]) {
      Assert.equal(typeof xulWin[name], "function", `52 method ${name}`);
    }

    Assert.ok(xulWin.docShell instanceof Ci.nsIDocShell);
    Assert.equal(xulWin.primaryTabParent, null);
    Assert.equal(xulWin.zLevel, Ci.nsIXULWindow.normalZ);
    xulWin.zLevel = Ci.nsIXULWindow.normalZ;

    xulWin.contextFlags = 7;
    Assert.equal(xulWin.contextFlags, 7);

    Assert.ok(xulWin.chromeFlags & Ci.nsIWebBrowserChrome.CHROME_OPENAS_CHROME);
    xulWin.chromeFlags =
      xulWin.chromeFlags & ~Ci.nsIWebBrowserChrome.CHROME_STATUSBAR;
    Assert.ok(!(xulWin.chromeFlags & Ci.nsIWebBrowserChrome.CHROME_STATUSBAR));

    Assert.throws(
      () => xulWin.getContentShellById("no-such-shell"),
      /NS_ERROR_FAILURE/
    );
    xulWin.addChildWindow(xulWin);
    xulWin.removeChildWindow(xulWin);

    let browserWindow = {
      QueryInterface: ChromeUtils.generateQI(["nsIXULBrowserWindow"]),
      setJSStatus() {},
      setOverLink() {},
      showTooltip() {},
      hideTooltip() {},
    };
    xulWin.XULBrowserWindow = browserWindow;
    Assert.ok(xulWin.XULBrowserWindow);
    xulWin.XULBrowserWindow = null;
    Assert.equal(xulWin.XULBrowserWindow, null);

    // The tree owner hands out the 52 window.
    let owner = xulWin.docShell
      .QueryInterface(Ci.nsIDocShellTreeItem)
      .treeOwner.QueryInterface(Ci.nsIInterfaceRequestor);
    Assert.ok(owner.getInterface(Ci.nsIXULWindow) instanceof Ci.nsIXULWindow);
  } finally {
    xulWin.QueryInterface(Ci.nsIBaseWindow).destroy();
  }
});
