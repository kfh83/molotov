/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

"use strict";

// Firefox 52's nsISelectionController beside the later
// nsISelectionController153 (both answered by PresShell).

function withController(aTest) {
  let browser = Services.appShell.createWindowlessBrowser(true);
  try {
    let doc = browser.document;
    doc.body.textContent = "hello world";
    let controller = browser.docShell
      .QueryInterface(Ci.nsIInterfaceRequestor)
      .getInterface(Ci.nsISelectionDisplay)
      .QueryInterface(Ci.nsISelectionController);
    aTest(controller, doc);
  } finally {
    browser.close();
  }
}

add_task(function test_iids_and_constants() {
  Assert.equal(
    Ci.nsISelectionController.number,
    "{3801c9d4-8e69-4bfc-9edb-b58278621f8f}"
  );
  Assert.notEqual(
    Ci.nsISelectionController153.number,
    Ci.nsISelectionController.number
  );
  // 52 selection types are bit flags.
  Assert.equal(Ci.nsISelectionController.SELECTION_IME_RAWINPUT, 4);
  Assert.equal(Ci.nsISelectionController.SELECTION_FIND, 128);
  Assert.equal(Ci.nsISelectionController.SELECTION_URLSTRIKEOUT, 512);
  Assert.equal(Ci.nsISelectionController.NUM_SELECTIONTYPES, 11);
  Assert.equal(Ci.nsISelectionController.SCROLL_CENTER_VERTICALLY, 16);
  Assert.equal(Ci.nsISelectionController.SCROLL_OVERFLOW_HIDDEN, 32);
  Assert.equal(Ci.nsISelectionController.SELECTION_HIGHLIGHT, undefined);
  Assert.equal(Ci.nsISelectionController.SCROLL_VERTICAL_CENTER, undefined);
  // 153 values.
  Assert.equal(Ci.nsISelectionController153.SELECTION_FIND, 8);
  Assert.equal(Ci.nsISelectionController153.NUM_SELECTIONTYPES, 13);
  Assert.equal(Ci.nsISelectionController153.SCROLL_OVERFLOW_HIDDEN, 8);
  Assert.equal(Ci.nsISelectionController153.SCROLL_FOR_CARET_MOVE, undefined);
});

add_task(function test_52_members() {
  withController((controller, doc) => {
    // A fresh 52 wrapper lacks the 153-only members.
    Assert.equal(typeof controller.getSelection153, "undefined");
    Assert.equal(typeof controller.paragraphMove, "undefined");
    Assert.equal(typeof controller.selectAll, "function");
    Assert.equal(typeof controller.checkVisibility, "function");

    // The 52 getSelection takes 52 values and returns the same Selection.
    let normal = controller.getSelection(
      Ci.nsISelectionController.SELECTION_NORMAL
    );
    Assert.equal(normal, doc.getSelection());
    let find = controller.getSelection(Ci.nsISelectionController.SELECTION_FIND);
    Assert.ok(find);
    Assert.notEqual(find, normal);

    controller.selectAll();
    // Selection.toString() drops content without frames (52's encoder did
    // too) and the windowless browser's document need not be laid out, so the
    // selected range is read instead.
    let selection = doc.getSelection();
    Assert.equal(selection.rangeCount, 1);
    Assert.equal(selection.getRangeAt(0).toString(), "hello world");

    // The 153 twin uses the 153 values for the same selections.
    let controller153 = controller.QueryInterface(Ci.nsISelectionController153);
    Assert.equal(
      controller153.getSelection153(
        Ci.nsISelectionController153.SELECTION_FIND
      ),
      find
    );
    controller.repaintSelection(Ci.nsISelectionController.SELECTION_FIND);
    controller153.repaintSelection153(
      Ci.nsISelectionController153.SELECTION_FIND
    );
  });
});
