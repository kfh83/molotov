/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

"use strict";

// Firefox 52's nsITreeView and nsITreeSelection beside the later
// nsITreeView153 and nsITreeSelection153. Native views and selections
// implement both; script views reach the tree through the 52 interface.

const XUL_NS =
  "http://www.mozilla.org/keymaster/gatekeeper/there.is.only.xul";

// A windowless browser's initial about:blank never starts layout, and a tree
// reaches its view through its body frame. Loading about:blank over it
// initializes the pres shell.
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

async function withTree(aTest) {
  let browser = Services.appShell.createWindowlessBrowser(true);
  try {
    let doc = await loadLaidOutBlank(browser);
    let tree = doc.createElementNS(XUL_NS, "tree");
    let cols = doc.createElementNS(XUL_NS, "treecols");
    let col = doc.createElementNS(XUL_NS, "treecol");
    col.id = "name";
    cols.appendChild(col);
    tree.appendChild(cols);
    tree.appendChild(doc.createElementNS(XUL_NS, "treechildren"));
    doc.body.appendChild(tree);
    aTest(tree, doc);
  } finally {
    browser.close();
  }
}

function makeView(aExtra) {
  let calls = [];
  let view = {
    calls,
    rowCount: 3,
    selection: null,
    getRowProperties: () => "",
    getCellProperties: () => "",
    getColumnProperties: () => "",
    isContainer: () => false,
    isContainerOpen: () => false,
    isContainerEmpty: () => false,
    isSeparator: () => false,
    isSorted: () => false,
    canDrop: () => false,
    drop() {},
    getParentIndex: () => -1,
    hasNextSibling: () => false,
    getLevel: () => 0,
    getImageSrc: () => "",
    getCellValue: () => "",
    getCellText: (row, col) => `${row}:${col.id}`,
    setTree(tree) {
      calls.push(["setTree", tree]);
    },
    toggleOpenState() {},
    cycleHeader() {},
    selectionChanged() {},
    cycleCell() {},
    isEditable: () => false,
    setCellValue() {},
    setCellText() {},
  };
  return Object.assign(view, aExtra);
}

function unwrap(aObject) {
  return aObject && aObject.wrappedJSObject ? aObject.wrappedJSObject : aObject;
}

add_task(function test_iids_and_constants() {
  Assert.equal(
    Ci.nsITreeView.number,
    "{091116f0-0bdc-4b32-b9c8-c8d5a37cb088}"
  );
  Assert.notEqual(Ci.nsITreeView153.number, Ci.nsITreeView.number);
  Assert.equal(
    Ci.nsITreeSelection.number,
    "{ab6fe746-300b-4ab4-abb9-1c0e3977874c}"
  );
  Assert.notEqual(Ci.nsITreeSelection153.number, Ci.nsITreeSelection.number);
  Assert.equal(
    Ci.nsITreeColumn.number,
    "{ae835ecf-6b32-4660-9b43-8a270df56e02}"
  );
  Assert.equal(
    Ci.nsITreeBoxObject.number,
    "{f3da0c5e-51f5-45f0-b2cd-6be3ab6847ae}"
  );

  // 52-only constants.
  Assert.equal(Ci.nsITreeView.PROGRESS_NORMAL, 1);
  Assert.equal(Ci.nsITreeView.PROGRESS_UNDETERMINED, 2);
  Assert.equal(Ci.nsITreeView.PROGRESS_NONE, 3);
  Assert.equal(Ci.nsITreeView153.PROGRESS_NORMAL, undefined);
  for (let iface of [Ci.nsITreeView, Ci.nsITreeView153]) {
    Assert.equal(iface.DROP_BEFORE, -1);
    Assert.equal(iface.DROP_ON, 0);
    Assert.equal(iface.DROP_AFTER, 1);
  }
});

add_task(async function test_52_script_view() {
  await withTree(tree => {
    // A 52 view: 52-only members, QI listing only the 52 interface.
    let view = makeView({
      getProgressMode: () => Ci.nsITreeView.PROGRESS_NONE,
      isSelectable: () => true,
      performAction() {},
      performActionOnRow() {},
      performActionOnCell() {},
      QueryInterface: ChromeUtils.generateQI(["nsITreeView"]),
    });
    tree.view = view;

    // The tree hands back the view script set.
    Assert.equal(unwrap(tree.view), view);

    // The tree called the 52 setTree with itself (the 52 box object) and
    // gave the view a 52 selection.
    Assert.equal(view.calls.length, 1);
    Assert.equal(view.calls[0][0], "setTree");
    Assert.equal(view.calls[0][1], tree);

    let selection = view.selection;
    Assert.ok(selection instanceof Ci.nsITreeSelection);
    Assert.equal(typeof selection.invertSelection, "function");
    Assert.ok("currentColumn" in selection);
    Assert.equal(selection.tree, tree);
    Assert.throws(() => selection.invertSelection(), /NS_ERROR_NOT_IMPLEMENTED/);

    selection.select(1);
    Assert.ok(selection.isSelected(1));
    Assert.equal(selection.count, 1);

    let column = tree.columns && tree.columns.getFirstColumn();
    if (column) {
      selection.currentColumn = column;
      Assert.equal(selection.currentColumn, column);
      selection.currentColumn = null;
      Assert.equal(selection.currentColumn, null);
    }

    // The same object answers the 153 twin.
    let selection153 = selection.QueryInterface(Ci.nsITreeSelection153);
    Assert.equal(selection153.tree, tree);
    Assert.ok(selection153.isSelected(1));

    // Setting the same view again keeps it.
    tree.view = view;
    Assert.equal(unwrap(tree.view), view);
    Assert.equal(view.calls.length, 1);
  });
});

add_task(async function test_153_script_view() {
  await withTree(tree => {
    // A 153 view: no 52-only members.
    let view = makeView({
      QueryInterface: ChromeUtils.generateQI(["nsITreeView", "nsITreeView153"]),
    });
    tree.view = view;
    Assert.equal(unwrap(tree.view), view);
    Assert.equal(view.calls.length, 1);
    Assert.equal(view.calls[0][1], tree);
    Assert.ok(view.selection instanceof Ci.nsITreeSelection153);

    // A plain object without QueryInterface works as well.
    let plain = makeView();
    tree.view = plain;
    Assert.equal(unwrap(tree.view), plain);
    // The old view was let go.
    Assert.equal(view.calls.length, 2);
    Assert.equal(view.calls[1][1], null);
    Assert.equal(plain.calls[0][1], tree);
  });
});

add_task(async function test_content_view() {
  await withTree(tree => {
    tree.view = null;
    let view = tree.view;
    Assert.ok(view, "the tree builds a content view");
    Assert.ok(view instanceof Ci.nsITreeView);
    Assert.ok(view instanceof Ci.nsITreeView153);
    Assert.equal(view.rowCount, 0);

    // 52 members on the content view.
    Assert.equal(view.PROGRESS_NONE, 3);
    Assert.equal(typeof view.getProgressMode, "function");
    Assert.equal(typeof view.isSelectable, "function");
    view.performAction("delete");
    view.performActionOnRow("delete", 0);
    view.selectionChanged();

    Assert.ok(view.selection instanceof Ci.nsITreeSelection);
    Assert.ok(view.selection instanceof Ci.nsITreeSelection153);
  });
});
