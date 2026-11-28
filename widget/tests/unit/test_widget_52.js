/* Any copyright is dedicated to the Public Domain.
https://creativecommons.org/publicdomain/zero/1.0/ */

// Widget and gfx interfaces Firefox 52 had and later versions removed.

"use strict";

const { AppConstants } = ChromeUtils.importESModule(
  "resource://gre/modules/AppConstants.sys.mjs"
);

const IIDS_52 = {
  nsIClipboardDragDropHookList: "{876a2015-6b66-11d7-8f18-0003938a9d96}",
  nsIClipboardDragDropHooks: "{e03e6c5e-0d84-4c0b-8739-e6b8d51922de}",
  nsIDatePicker: "{7becfc64-966b-4d53-87d2-9161f36bd3b3}",
  nsIDatePickerShownCallback: "{13388a28-1b0b-4218-a31b-588f7a4ec26c}",
  nsIIdleService: "{cc52f19a-63ae-4a1c-9cc3-e79eace0b471}",
  nsIIdleServiceInternal: "{7b89a2e7-ed12-42e0-b86d-4984239abd7b}",
  nsIJumpListItem: "{acb8fb3c-e1b0-4044-8a50-e52c3e7c1057}",
  nsIJumpListLink: "{76ea47b1-c797-49b3-9f18-5e740a688524}",
  nsIJumpListSeparator: "{69a2d5c5-14dc-47da-925d-869e0bd64d27}",
  nsIJumpListShortcut: "{cbe3a37c-bce1-4fec-80a5-5ffbc7f33eea}",
  nsIPrinterEnumerator: "{5e738fff-404c-4c94-9189-e8f2cce93e94}",
  nsIScriptableRegion: "{a5f44cc7-2820-489b-b817-ae8a08506ff6}",
};

const PRINTING = AppConstants.platform != "android";

add_setup(function () {
  do_get_profile();
});

add_task(function test_iids() {
  for (let [name, iid] of Object.entries(IIDS_52)) {
    Assert.ok(Ci[name], `${name} exists`);
    Assert.equal(Ci[name].number, iid, `${name} has its 52 IID`);
  }
  // nsIPrintSession is not scriptable, as in 52.
  Assert.equal(Ci.nsIPrintSession, undefined);

  for (let name of [
    "nsIUserIdleService",
    "nsIUserIdleServiceInternal",
    "nsIPrinterList",
  ]) {
    Assert.ok(
      !Object.values(IIDS_52).includes(Ci[name].number),
      `${name} has its own IID`
    );
  }

  Assert.equal(Ci.nsIJumpListItem.JUMPLIST_ITEM_EMPTY, 0);
  Assert.equal(Ci.nsIJumpListItem.JUMPLIST_ITEM_SEPARATOR, 1);
  Assert.equal(Ci.nsIJumpListItem.JUMPLIST_ITEM_LINK, 2);
  Assert.equal(Ci.nsIJumpListItem.JUMPLIST_ITEM_SHORTCUT, 3);
});

add_task(function test_idle_service() {
  let svc = Cc["@mozilla.org/widget/idleservice;1"].getService(
    Ci.nsIIdleService
  );
  for (let m of ["idleTime", "addIdleObserver", "removeIdleObserver"]) {
    Assert.ok(m in svc, `nsIIdleService.${m}`);
  }
  Assert.ok(!("disabled" in svc), "153-only member absent");
  Assert.equal(typeof svc.idleTime, "number");

  let observer = { observe() {} };
  svc.addIdleObserver(observer, 3600);
  svc.removeIdleObserver(observer, 3600);

  svc.QueryInterface(Ci.nsIIdleServiceInternal).resetIdleTimeOut(0);

  // head.js swaps a mock in for the 153 contract; do_get_idle restores it.
  Assert.equal(
    svc,
    do_get_idle(),
    "The 52 contract reaches the user idle service"
  );
  Assert.ok(svc.QueryInterface(Ci.nsIUserIdleServiceInternal));
});

add_task(function test_scriptable_region() {
  let region = Cc["@mozilla.org/gfx/region;1"].createInstance(
    Ci.nsIScriptableRegion
  );
  region.init();
  Assert.ok(region.isEmpty());
  Assert.equal(region.getRects(), null);

  region.setToRect(0, 0, 10, 10);
  region.unionRect(20, 0, 10, 10);
  Assert.ok(!region.isEmpty());
  Assert.deepEqual(region.getRects(), [0, 0, 10, 10, 20, 0, 10, 10]);

  let x = {},
    y = {},
    w = {},
    h = {};
  region.getBoundingBox(x, y, w, h);
  Assert.deepEqual([x.value, y.value, w.value, h.value], [0, 0, 30, 10]);

  Assert.ok(region.containsRect(2, 2, 5, 5));
  Assert.ok(!region.containsRect(5, 0, 20, 10));

  let other = Cc["@mozilla.org/gfx/region;1"].createInstance(
    Ci.nsIScriptableRegion
  );
  other.setToRegion(region);
  Assert.ok(other.isEqualRegion(region));

  other.subtractRect(20, 0, 10, 10);
  Assert.deepEqual(other.getRects(), [0, 0, 10, 10]);
  other.offset(5, 5);
  Assert.deepEqual(other.getRects(), [5, 5, 10, 10]);
  other.intersectRect(0, 0, 10, 10);
  Assert.deepEqual(other.getRects(), [5, 5, 5, 5]);

  region.intersectRegion(other);
  Assert.deepEqual(region.getRects(), [5, 5, 5, 5]);
  region.unionRegion(other);
  region.subtractRegion(other);
  Assert.ok(region.isEmpty());
});

add_task(
  { skip_if: () => !PRINTING },
  function test_print_session() {
    let session = Cc["@mozilla.org/gfx/printsession;1"].createInstance(
      Ci.nsISupports
    );
    Assert.ok(session.QueryInterface(Ci.nsISupportsWeakReference));
  }
);

add_task(
  { skip_if: () => !PRINTING },
  function test_printer_enumerator() {
    let enumerator = Cc["@mozilla.org/gfx/printerenumerator;1"].getService(
      Ci.nsIPrinterEnumerator
    );
    for (let m of [
      "defaultPrinterName",
      "initPrintSettingsFromPrinter",
      "printerNameList",
    ]) {
      Assert.ok(m in enumerator, `nsIPrinterEnumerator.${m}`);
    }
    Assert.ok(!("systemDefaultPrinterName" in enumerator));

    let names = enumerator.printerNameList;
    Assert.ok(names instanceof Ci.nsIStringEnumerator);
    while (names.hasMore()) {
      Assert.equal(typeof names.getNext(), "string");
    }

    if (AppConstants.platform == "win") {
      Assert.equal(typeof enumerator.defaultPrinterName, "string");
      let settings = Cc["@mozilla.org/gfx/printsettings-service;1"].getService(
        Ci.nsIPrintSettingsService
      ).newPrintSettings;
      // An empty printer name leaves the settings alone, as in 52.
      enumerator.initPrintSettingsFromPrinter("", settings);
    }

    Assert.ok(enumerator.QueryInterface(Ci.nsIPrinterList));
  }
);

add_task(
  { skip_if: () => AppConstants.platform != "win" },
  function test_jump_list_items() {
    let item = Cc["@mozilla.org/windows-jumplistitem;1"].createInstance(
      Ci.nsIJumpListItem
    );
    Assert.equal(item.type, Ci.nsIJumpListItem.JUMPLIST_ITEM_EMPTY);

    let sep1 = Cc["@mozilla.org/windows-jumplistseparator;1"].createInstance(
      Ci.nsIJumpListSeparator
    );
    let sep2 = Cc["@mozilla.org/windows-jumplistseparator;1"].createInstance(
      Ci.nsIJumpListSeparator
    );
    Assert.equal(sep1.type, Ci.nsIJumpListItem.JUMPLIST_ITEM_SEPARATOR);
    Assert.ok(sep1.equals(sep2));
    Assert.ok(!sep1.equals(item));

    let uri = Services.io.newURI("https://example.com/");
    let link = Cc["@mozilla.org/windows-jumplistlink;1"].createInstance(
      Ci.nsIJumpListLink
    );
    Assert.equal(link.type, Ci.nsIJumpListItem.JUMPLIST_ITEM_LINK);
    Assert.throws(() => link.uriHash, /NS_ERROR_NOT_AVAILABLE/);
    link.uri = uri;
    link.uriTitle = "Example";
    Assert.ok(link.uri.equals(uri));
    Assert.equal(link.uriTitle, "Example");
    Assert.equal(typeof link.uriHash, "string");
    Assert.ok(link.uriHash.length);
    Assert.ok(link.compareHash(Services.io.newURI("https://example.com/")));
    Assert.ok(!link.compareHash(Services.io.newURI("https://example.org/")));

    let link2 = Cc["@mozilla.org/windows-jumplistlink;1"].createInstance(
      Ci.nsIJumpListLink
    );
    link2.uri = Services.io.newURI("https://example.com/");
    link2.uriTitle = "Example";
    Assert.ok(link.equals(link2));
    link2.uriTitle = "Other";
    Assert.ok(!link.equals(link2));

    let shortcut = Cc[
      "@mozilla.org/windows-jumplistshortcut;1"
    ].createInstance(Ci.nsIJumpListShortcut);
    Assert.equal(shortcut.type, Ci.nsIJumpListItem.JUMPLIST_ITEM_SHORTCUT);

    let app = Cc[
      "@mozilla.org/uriloader/local-handler-app;1"
    ].createInstance(Ci.nsILocalHandlerApp);
    app.executable = Services.dirsvc.get("XREExeF", Ci.nsIFile);
    app.name = "App";
    shortcut.app = app;
    Assert.ok(shortcut.app.equals(app));
    shortcut.iconIndex = 2;
    Assert.equal(shortcut.iconIndex, 2);
    shortcut.faviconPageUri = uri;
    Assert.ok(shortcut.faviconPageUri.equals(uri));

    let missing = Cc[
      "@mozilla.org/uriloader/local-handler-app;1"
    ].createInstance(Ci.nsILocalHandlerApp);
    let file = Services.dirsvc.get("TmpD", Ci.nsIFile);
    file.append("no-such-app-52.exe");
    missing.executable = file;
    let shortcut2 = Cc[
      "@mozilla.org/windows-jumplistshortcut;1"
    ].createInstance(Ci.nsIJumpListShortcut);
    Assert.throws(
      () => (shortcut2.app = missing),
      /NS_ERROR_FILE_NOT_FOUND/,
      "Shortcuts need an existing executable"
    );
    Assert.ok(!shortcut.equals(shortcut2));
    shortcut2.app = app;
    Assert.ok(shortcut.equals(shortcut2));
    Assert.ok(!shortcut.equals(link));
  }
);
