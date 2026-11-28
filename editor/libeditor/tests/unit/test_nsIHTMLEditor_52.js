/* Any copyright is dedicated to the Public Domain.
   http://creativecommons.org/publicdomain/zero/1.0/ */

"use strict";

const IIDS_52 = {
  nsIHTMLEditor: "{87ee993e-985f-4a43-a974-0d9512da2fb0}",
  nsITableEditor: "{4805e684-49b9-11d3-9ce4-ed60bd6cb5bc}",
  nsIEditorMailSupport: "{fdf23301-4a94-11d3-9ce4-9960496c41bc}",
  nsIHTMLAbsPosEditor: "{91375f52-20e6-4757-9835-eb04fabe5498}",
  nsIHTMLInlineTableEditor: "{eda2e65c-a758-451f-9b05-77cb8de74ed2}",
  nsIHTMLObjectResizer: "{8b396020-69d3-451f-80c1-1a96a7da25a9}",
};

add_task(function test_iids() {
  for (let [name, iid] of Object.entries(IIDS_52)) {
    Assert.equal(Ci[name].number, iid, `${name} has the 52 IID`);
    Assert.ok(Ci[name + "153"], `${name}153 exists`);
    Assert.notEqual(Ci[name + "153"].number, iid);
  }
  Assert.equal(Ci.nsIHTMLEditor.eJustify, 3);
  Assert.equal(Ci.nsITableEditor.ePreviousRow, 2);
  Assert.equal(Ci.nsIHTMLObjectResizer.eBottomRight, 7);
});

// A windowless browser's initial about:blank never starts layout, and the
// table members read the cell frames (52's did too). Loading about:blank
// over it initializes the pres shell.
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

add_task(async function test_html_editor() {
  let browser = Services.appShell.createWindowlessBrowser(false);
  registerCleanupFunction(() => browser.close());
  let doc = await loadLaidOutBlank(browser);
  doc.documentElement.innerHTML =
    "<head></head><body><p id='p'><b id='b'>foo</b></p>" +
    "<table id='t'><tr><td id='c00'>a</td><td id='c01'>b</td></tr>" +
    "<tr><td id='c10'>c</td><td id='c11'>d</td></tr></table></body>";
  doc.designMode = "on";

  let editor = browser.docShell.editingSession.getEditorForWindow(
    doc.defaultView
  );
  Assert.ok(editor, "designMode creates an editor");

  // A fresh 52 wrapper shows the 52 members and not the 153 ones.
  let tableEditor = editor.QueryInterface(Ci.nsITableEditor);
  Assert.equal(typeof tableEditor.getFirstSelectedCell, "function");
  Assert.equal(typeof tableEditor.getNextSelectedCell, "function");
  Assert.equal(typeof tableEditor.getCellAt, "function");
  Assert.equal(tableEditor.getSelectedCells, undefined);
  Assert.equal(tableEditor.getCellAt153, undefined);

  // The editor answers both twins of every interface.
  for (let name of Object.keys(IIDS_52)) {
    Assert.ok(editor instanceof Ci[name], `editor is ${name}`);
    Assert.ok(editor instanceof Ci[name + "153"], `editor is ${name}153`);
  }

  let htmlEditor = editor.QueryInterface(Ci.nsIHTMLEditor);
  let textNode = doc.getElementById("b").firstChild;

  // 52-shaped calls.
  let p = htmlEditor.getElementOrParentByTagName("p", textNode);
  Assert.equal(p.id, "p");
  Assert.equal(htmlEditor.nodeIsBlock(p), true);
  Assert.equal(htmlEditor.nodeIsBlock(doc.getElementById("b")), false);

  let cell = doc.getElementById("c11");
  let row = {};
  let col = {};
  tableEditor.getCellIndexes(cell, row, col);
  Assert.equal(row.value, 1);
  Assert.equal(col.value, 1);
  Assert.equal(
    tableEditor.getCellAt(doc.getElementById("t"), 1, 0).id,
    "c10"
  );

  let selection = doc.getSelection();
  selection.removeAllRanges();
  for (let id of ["c00", "c11"]) {
    let range = doc.createRange();
    range.selectNode(doc.getElementById(id));
    selection.addRange(range);
  }
  let rangeOut = {};
  Assert.equal(tableEditor.getFirstSelectedCell(rangeOut).id, "c00");
  Assert.ok(rangeOut.value, "getFirstSelectedCell returns the range");
  Assert.equal(tableEditor.getNextSelectedCell({}).id, "c11");

  // 52 members taking an nsIAtom have no 153 equivalent.
  Assert.throws(
    () => htmlEditor.addDefaultProperty(null, "", ""),
    /NS_ERROR_NOT_IMPLEMENTED/
  );

  // The renamed 153 members stay reachable through the twin.
  let tableEditor153 = editor.QueryInterface(Ci.nsITableEditor153);
  Assert.equal(
    tableEditor153.getCellAt153(doc.getElementById("t"), 0, 1).id,
    "c01"
  );
  Assert.equal(tableEditor153.getSelectedCells().length, 2);
  let htmlEditor153 = editor.QueryInterface(Ci.nsIHTMLEditor153);
  Assert.equal(
    htmlEditor153.getElementOrParentByTagName153("p", textNode).id,
    "p"
  );
});
