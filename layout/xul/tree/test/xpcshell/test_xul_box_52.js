/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

"use strict";

// Firefox 52's box object, tree column, tree content view and slider
// listener interfaces. Trees, their columns and content views answer the 52
// tree interfaces through tear-offs.

const XUL_NS =
  "http://www.mozilla.org/keymaster/gatekeeper/there.is.only.xul";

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

add_task(function test_iids() {
  const iids = {
    nsIBoxObject: "{ce572460-b0f2-4650-a9e7-c53a99d3b6ad}",
    nsISliderListener: "{e5b3074e-ee18-4538-83b9-2487d90a2a34}",
    nsITreeBoxObject: "{f3da0c5e-51f5-45f0-b2cd-6be3ab6847ae}",
    nsITreeColumn: "{ae835ecf-6b32-4660-9b43-8a270df56e02}",
    nsITreeColumns: "{f8a8d6b4-6788-438d-9009-7142798767ab}",
    nsITreeContentView: "{5ef62896-0c0a-41f1-bb3c-44a60f5dfdab}",
  };
  for (let [name, iid] of Object.entries(iids)) {
    Assert.equal(Ci[name].number, iid, name);
  }
  Assert.equal(Ci.nsITreeColumn.TYPE_PASSWORD, 4);
  // 52 declared these non-scriptable.
  for (let name of [
    "nsIBrowserBoxObject",
    "nsIContainerBoxObject",
    "nsIListBoxObject",
    "nsIMenuBoxObject",
    "nsIScrollBoxObject",
  ]) {
    Assert.ok(!(name in Ci), name);
  }
});

add_task(function test_slider_listener_from_script() {
  let calls = [];
  let listener = {
    QueryInterface: ChromeUtils.generateQI(["nsISliderListener"]),
    valueChanged(which, value, userChanged) {
      calls.push([which, value, userChanged]);
    },
    dragStateChanged(dragging) {
      calls.push([dragging]);
    },
  };
  Assert.ok(listener.QueryInterface(Ci.nsISliderListener));
});

add_task(async function test_tree_answers_52_interfaces() {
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

    Assert.ok(tree instanceof Ci.nsITreeBoxObject);
    let columns = tree.columns;
    Assert.ok(columns instanceof Ci.nsITreeColumns);
    Assert.equal(columns.count, 1);
    let column = columns.getFirstColumn();
    Assert.ok(column instanceof Ci.nsITreeColumn);
    Assert.equal(column.id, "name");
    Assert.equal(columns.getNamedColumn("name"), column);

    tree.view = null;
    let view = tree.view;
    Assert.ok(view instanceof Ci.nsITreeContentView);
    Assert.ok(view instanceof Ci.nsITreeView);

    let other = doc.createElementNS(XUL_NS, "box");
    Assert.ok(!(other instanceof Ci.nsITreeBoxObject));
  } finally {
    browser.close();
  }
});
