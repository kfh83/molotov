/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

"use strict";

// Firefox 52's nsISelectionListener beside the later nsISelectionListener153.
// A JS 52 listener added through Selection.addSelectionListener reaches the
// native 153 notification through an adapter.

add_task(function test_iids_and_constants() {
  Assert.equal(
    Ci.nsISelectionListener.number,
    "{45686299-ae2b-46bc-9502-c56c35691ab9}"
  );
  Assert.notEqual(
    Ci.nsISelectionListener153.number,
    Ci.nsISelectionListener.number
  );
  Assert.equal(Ci.nsISelectionListener.SELECTALL_REASON, 16);
  Assert.equal(Ci.nsISelectionListener.JS_REASON, undefined);
  Assert.equal(Ci.nsISelectionListener.WORD_AMOUNT, undefined);
  Assert.equal(Ci.nsISelectionListener153.JS_REASON, 256);
  Assert.equal(Ci.nsISelectionListener153.WORD_AMOUNT, 2);
});

add_task(function test_52_listener() {
  let browser = Services.appShell.createWindowlessBrowser(true);
  try {
    let doc = browser.document;
    doc.body.textContent = "hello";
    let sel = doc.getSelection();
    let calls = [];
    let listener = {
      QueryInterface: ChromeUtils.generateQI(["nsISelectionListener"]),
      notifySelectionChanged(...args) {
        calls.push(args);
      },
    };
    sel.addSelectionListener(listener);
    sel.selectAllChildren(doc.body);
    Assert.equal(calls.length, 1);
    // 52 shape: (document, selection, reason), no amount.
    Assert.equal(calls[0].length, 3);
    Assert.equal(calls[0][0], doc);
    Assert.equal(calls[0][1], sel);
    Assert.ok(calls[0][2] & Ci.nsISelectionListener153.JS_REASON);

    sel.removeSelectionListener(listener);
    sel.collapseToStart();
    Assert.equal(calls.length, 1);
  } finally {
    browser.close();
  }
});
