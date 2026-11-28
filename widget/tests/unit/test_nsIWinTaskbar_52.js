/* Any copyright is dedicated to the Public Domain.
https://creativecommons.org/publicdomain/zero/1.0/ */

// nsIWinTaskbar, nsIJumpListBuilder, nsITaskbarPreviewController,
// nsITaskbarOverlayIconController and nsIWindowsUIUtils are declared as in
// Firefox 52; later declarations live on their 153 twins.

"use strict";

const IIDS_52 = {
  nsIWinTaskbar: "{11751471-9246-4c72-a80f-0c7df765d640}",
  nsIJumpListBuilder: "{1fe6a9cd-2b18-4dd5-a176-c2b32fa4f683}",
  nsITaskbarPreviewController: "{8b427646-e446-4941-ae0b-c1122a173a68}",
  nsITaskbarOverlayIconController: "{b1858889-a698-428a-a14b-b5d60cff6de2}",
  nsIWindowsUIUtils: "{aa8a0ecf-96a1-418c-b80e-f24ae18bbedc}",
};

function newArray() {
  return Cc["@mozilla.org/array;1"].createInstance(Ci.nsIMutableArray);
}

add_setup(function () {
  // Jump list builders shut their IO thread down at profile-before-change.
  do_get_profile();
});

add_task(function test_iids() {
  for (let [name, iid] of Object.entries(IIDS_52)) {
    Assert.equal(Ci[name].number, iid, `${name} has its 52 IID`);
    Assert.ok(Ci[name + "153"], `${name}153 exists`);
    Assert.notEqual(Ci[name + "153"].number, iid, `${name}153 differs`);
  }

  Assert.equal(Ci.nsIJumpListBuilder.JUMPLIST_CATEGORY_TASKS, 0);
  Assert.equal(Ci.nsIJumpListBuilder.JUMPLIST_CATEGORY_RECENT, 1);
  Assert.equal(Ci.nsIJumpListBuilder.JUMPLIST_CATEGORY_FREQUENT, 2);
  Assert.equal(Ci.nsIJumpListBuilder.JUMPLIST_CATEGORY_CUSTOMLIST, 3);
  Assert.equal(Ci.nsIJumpListBuilder153.JUMPLIST_CATEGORY_TASKS, undefined);
});

add_task(function test_preview_controllers() {
  // Script controllers may implement either declaration. A plain script
  // object is never |instanceof| an interface (52 only answered for native
  // reflectors), so check what native callers see: its QueryInterface.
  let controller = {
    QueryInterface: ChromeUtils.generateQI([
      "nsITaskbarPreviewController",
      "nsITaskbarPreviewController153",
    ]),
  };
  Assert.ok(!(controller instanceof Ci.nsITaskbarPreviewController));
  Assert.equal(
    controller.QueryInterface(Ci.nsITaskbarPreviewController),
    controller
  );
  Assert.equal(
    controller.QueryInterface(Ci.nsITaskbarPreviewController153),
    controller
  );
});

add_task(function test_wintaskbar() {
  let taskbar = Cc["@mozilla.org/windows-taskbar;1"].createInstance(
    Ci.nsIWinTaskbar
  );
  Assert.ok(taskbar instanceof Ci.nsIWinTaskbar153);
  Assert.equal(typeof taskbar.available, "boolean");

  // 52 members; the HWND form stays [noscript].
  Assert.equal(typeof taskbar.prepareFullScreen, "function");
  Assert.ok(!("prepareFullScreenHWND" in taskbar));
  Assert.equal(typeof taskbar.createJumpListBuilder, "function");
  // Class info exposes the 153 twin on every wrapper.
  Assert.equal(typeof taskbar.createJumpListBuilder153, "function");
  Assert.equal(typeof taskbar.getGroupIdForWindow, "function");

  // NS_ERROR_INVALID_POINTER shares 0x80070057 with NS_ERROR_ILLEGAL_VALUE,
  // the name XPConnect reports.
  Assert.throws(
    () => taskbar.prepareFullScreen(null, true),
    /NS_ERROR_ILLEGAL_VALUE/,
    "52 prepareFullScreen takes a window"
  );
  Assert.throws(() => taskbar.getTaskbarProgress(null), /NS_ERROR/);
});

add_task(function test_jumplistbuilder_52() {
  let taskbar = Cc["@mozilla.org/windows-taskbar;1"].getService(
    Ci.nsIWinTaskbar
  );
  let builder = taskbar.createJumpListBuilder();
  Assert.ok(builder instanceof Ci.nsIJumpListBuilder);

  // A fresh 52 wrapper has no 153 members.
  Assert.ok(!("populateJumpList" in builder));
  Assert.ok(!("checkForRemovals" in builder));
  Assert.ok(!("clearJumpList" in builder));
  Assert.equal(builder.JUMPLIST_CATEGORY_TASKS, 0);
  Assert.equal(typeof builder.available, "number");
  Assert.equal(builder.isListCommitted, false);

  if (builder.available) {
    Assert.equal(typeof builder.maxListItems, "number");
    Assert.ok(builder.maxListItems >= 0);

    if (builder.initListBuild(newArray())) {
      Assert.throws(
        () => taskbar.createJumpListBuilder(),
        /NS_ERROR_ALREADY_INITIALIZED/,
        "Only one 52 list build at a time"
      );
      Assert.equal(
        typeof builder.addListToBuild(
          builder.JUMPLIST_CATEGORY_TASKS,
          newArray()
        ),
        "boolean",
        "An empty task list reaches the destination list"
      );
      let items = newArray();
      items.appendElement(
        Cc["@mozilla.org/supports-string;1"].createInstance(
          Ci.nsISupportsString
        ),
        false
      );
      items.appendElement(
        Cc["@mozilla.org/windows-jumplistseparator;1"].createInstance(
          Ci.nsIJumpListSeparator
        ),
        false
      );
      Assert.equal(
        typeof builder.addListToBuild(builder.JUMPLIST_CATEGORY_TASKS, items),
        "boolean",
        "Elements that aren't nsIJumpListItem are skipped; separators are added"
      );
      let link = Cc["@mozilla.org/windows-jumplistlink;1"].createInstance(
        Ci.nsIJumpListLink
      );
      link.uri = Services.io.newURI("https://example.com/");
      link.uriTitle = "Example";
      let custom = newArray();
      custom.appendElement(
        Cc["@mozilla.org/windows-jumplistseparator;1"].createInstance(
          Ci.nsIJumpListSeparator
        ),
        false
      );
      Assert.equal(
        typeof builder.addListToBuild(
          builder.JUMPLIST_CATEGORY_CUSTOMLIST,
          custom,
          "Custom"
        ),
        "boolean",
        "Items convert to shell objects in custom lists"
      );
      let tasks = newArray();
      tasks.appendElement(link, false);
      Assert.throws(
        () => builder.addListToBuild(builder.JUMPLIST_CATEGORY_TASKS, tasks),
        /NS_ERROR_ILLEGAL_VALUE/,
        "Task lists only take shortcuts and separators"
      );
      builder.abortListBuild();
    }
    Assert.equal(builder.isListCommitted, false);
  }

  let builder153 = builder.QueryInterface(Ci.nsIJumpListBuilder153);
  Assert.equal(typeof builder153.populateJumpList, "function");
  Assert.equal(typeof builder153.clearRecentsList, "function");

  let other = taskbar
    .QueryInterface(Ci.nsIWinTaskbar153)
    .createJumpListBuilder153(false);
  Assert.ok(other instanceof Ci.nsIJumpListBuilder153);
  Assert.ok(other instanceof Ci.nsIJumpListBuilder);
});

add_task(function test_windowsuiutils_52() {
  let uiUtils = Cc["@mozilla.org/windows-ui-utils;1"].createInstance(
    Ci.nsIWindowsUIUtils
  );
  Assert.ok("inTabletMode" in uiUtils);
  Assert.equal(typeof uiUtils.updateTabletModeState, "function");
  Assert.ok(!("inWin10TabletMode" in uiUtils));
  Assert.ok(!("inWin11TabletMode" in uiUtils));
  Assert.ok(!("shareUrl" in uiUtils));

  uiUtils.updateTabletModeState();
  Assert.equal(typeof uiUtils.inTabletMode, "boolean");

  let uiUtils153 = uiUtils.QueryInterface(Ci.nsIWindowsUIUtils153);
  Assert.equal(
    uiUtils.inTabletMode,
    uiUtils153.inWin10TabletMode || uiUtils153.inWin11TabletMode
  );
  Assert.equal(typeof uiUtils153.systemSmallIconSize, "number");
});
