/* Any copyright is dedicated to the Public Domain.
   http://creativecommons.org/publicdomain/zero/1.0/ */

"use strict";

const IIDS_52 = {
  nsIEditor: "{094be624-f0bf-400f-89e2-6a84baab9474}",
  nsIEditActionListener: "{b22907b1-ee93-11d2-8d50-000064657374}",
  nsIDocumentStateListener: "{050cdc00-3b8e-11d3-9ce4-a458f454fcbc}",
  nsIEditingSession: "{24f963d1-e6fc-43ea-a206-99ac5fcc5265}",
};

function createDesignModeEditor() {
  let browser = Services.appShell.createWindowlessBrowser(false);
  registerCleanupFunction(() => browser.close());
  let doc = browser.document;
  doc.documentElement.innerHTML =
    "<head></head><body><p id='p' class='c'>foo</p><p id='q'>bar</p></body>";
  doc.designMode = "on";
  let editingSession = browser.docShell.editingSession;
  let editor = editingSession.getEditorForWindow(doc.defaultView);
  Assert.ok(editor, "designMode creates an editor");
  return { browser, doc, editingSession, editor };
}

add_task(function test_iids() {
  for (let [name, iid] of Object.entries(IIDS_52)) {
    Assert.equal(Ci[name].number, iid, `${name} has the 52 IID`);
    Assert.ok(Ci[name + "153"], `${name}153 exists`);
    Assert.notEqual(Ci[name + "153"].number, iid, `${name}153 has a new IID`);
  }
  // Constants both twins declare.
  Assert.equal(Ci.nsIEditor.eNoStrip, 1);
  Assert.equal(Ci.nsIEditingSession.eEditorErrorUnknown, 9);
  // 153-only constants are on the 153 twin only.
  Assert.equal(Ci.nsIEditor.eEditorReadonlyMask, undefined);
  Assert.equal(Ci.nsIEditor153.eEditorReadonlyMask, 0x0008);
});

add_task(function test_editor() {
  let { doc, editor } = createDesignModeEditor();
  let p = doc.getElementById("p");

  // The class info lists the 52 nsIEditor first: its members win.
  Assert.ok(editor instanceof Ci.nsIEditor);
  Assert.equal(typeof editor.canUndo, "function", "52 canUndo() method");
  Assert.equal(typeof editor.getAttributeValue, "function");
  Assert.equal(typeof editor.cloneAttribute, "function");
  Assert.equal(typeof editor.createNode, "function");
  Assert.equal(typeof editor.addEditorObserver, "function");
  Assert.equal(typeof editor.contentsMIMEType, "string");
  Assert.equal(editor.document, doc);
  Assert.equal(editor.rootElement, doc.body);
  Assert.ok(editor.transactionManager instanceof Ci.nsITransactionManager);

  let value = {};
  Assert.ok(editor.getAttributeValue(p, "class", value));
  Assert.equal(value.value, "c");
  Assert.ok(!editor.getAttributeValue(p, "title", {}));

  editor.setAttribute(p, "title", "t");
  Assert.equal(p.getAttribute("title"), "t");
  Assert.equal(editor.numberOfUndoItems, 1);
  let isEnabled = {};
  let canUndo = {};
  editor.canUndo(isEnabled, canUndo);
  Assert.ok(isEnabled.value);
  Assert.ok(canUndo.value);
  editor.undo(1);
  Assert.ok(!p.hasAttribute("title"), "52 undo(count) undid the change");
  Assert.equal(editor.numberOfRedoItems, 1);
  editor.redo(1);
  Assert.equal(p.getAttribute("title"), "t");

  let q = doc.getElementById("q");
  editor.cloneAttribute("class", q, p);
  Assert.equal(q.getAttribute("class"), "c");

  let span = editor.createNode("span", p, 0);
  Assert.equal(span.localName, "span");
  Assert.equal(p.firstChild, span);
  editor.deleteNode(span);
  Assert.equal(span.parentNode, null);

  Assert.throws(
    () => editor.splitNode(p.firstChild, 1, {}),
    /NS_ERROR_NOT_IMPLEMENTED/
  );

  // The 153 twin, with its renamed members.
  let editor153 = editor.QueryInterface(Ci.nsIEditor153);
  Assert.equal(typeof editor153.canUndo153, "boolean");
  Assert.ok(editor153.canUndo153);
  editor153.undo153();
  Assert.equal(span.parentNode, p, "undo153 undid the last deleteNode");
  Assert.equal(typeof editor153.contentsMIMEType153, "string");
  Assert.equal(typeof editor153.insertText, "function");
  // 153 reports the text length for plaintext editors only.
  Assert.ok("textLength" in editor153);
});

add_task(function test_edit_action_listeners() {
  let { doc, editor } = createDesignModeEditor();
  let text = doc.getElementById("p").firstChild;

  let calls52 = [];
  let listener52 = {
    QueryInterface: ChromeUtils.generateQI(["nsIEditActionListener"]),
    WillCreateNode() {},
    DidCreateNode() {},
    WillInsertNode() {},
    DidInsertNode() {},
    WillDeleteNode() {},
    DidDeleteNode() {},
    WillSplitNode() {},
    DidSplitNode() {},
    WillJoinNodes() {},
    DidJoinNodes() {},
    WillInsertText() {},
    DidInsertText(aTextNode, aOffset, aString) {
      calls52.push(["DidInsertText", aTextNode, aOffset, aString]);
    },
    WillDeleteText(aTextNode, aOffset, aLength) {
      calls52.push(["WillDeleteText", aTextNode, aOffset, aLength]);
    },
    DidDeleteText() {},
    WillDeleteSelection(aSelection) {
      calls52.push(["WillDeleteSelection", aSelection]);
    },
    DidDeleteSelection() {},
  };
  let calls153 = [];
  let listener153 = {
    QueryInterface: ChromeUtils.generateQI(["nsIEditActionListener153"]),
    DidDeleteNode() {},
    DidInsertText(aTextNode, aOffset, aString) {
      calls153.push(["DidInsertText", aTextNode, aOffset, aString]);
    },
    WillDeleteText() {},
    WillDeleteRanges() {},
  };

  editor.addEditActionListener(listener52);
  // Adding it twice keeps one registration.
  editor.addEditActionListener(listener52);
  editor.addEditActionListener153(listener153);

  let selection = doc.getSelection();
  selection.collapse(text, 3);
  editor.QueryInterface(Ci.nsIEditor153).insertText("X");
  Assert.deepEqual(
    calls52,
    [["DidInsertText", text, 3, "X"]],
    "52 listener got DidInsertText once"
  );
  Assert.deepEqual(calls153, [["DidInsertText", text, 3, "X"]]);

  calls52 = [];
  selection.setBaseAndExtent(text, 0, text, 2);
  editor.deleteSelection(Ci.nsIEditor.eNext, Ci.nsIEditor.eStrip);
  Assert.ok(
    calls52.some(
      c =>
        (c[0] == "WillDeleteText" && c[1] == text && c[3] == 2) ||
        c[0] == "WillDeleteSelection"
    ),
    "52 listener got WillDeleteText or WillDeleteSelection"
  );

  editor.removeEditActionListener(listener52);
  editor.removeEditActionListener153(listener153);
  calls52 = [];
  calls153 = [];
  selection.collapse(text, 0);
  editor.QueryInterface(Ci.nsIEditor153).insertText("Y");
  Assert.deepEqual(calls52, [], "removed 52 listener isn't notified");
  Assert.deepEqual(calls153, [], "removed 153 listener isn't notified");
});

add_task(function test_document_state_listeners() {
  let { doc, editor } = createDesignModeEditor();
  let text = doc.getElementById("p").firstChild;

  let dirty52 = [];
  let listener52 = {
    QueryInterface: ChromeUtils.generateQI(["nsIDocumentStateListener"]),
    NotifyDocumentCreated() {},
    NotifyDocumentWillBeDestroyed() {},
    NotifyDocumentStateChanged(aNowDirty) {
      dirty52.push(aNowDirty);
    },
  };
  let dirty153 = [];
  let listener153 = {
    QueryInterface: ChromeUtils.generateQI(["nsIDocumentStateListener153"]),
    NotifyDocumentWillBeDestroyed() {},
    NotifyDocumentStateChanged(aNowDirty) {
      dirty153.push(aNowDirty);
    },
  };
  editor.addDocumentStateListener(listener52);
  editor.addDocumentStateListener153(listener153);

  doc.getSelection().collapse(text, 0);
  editor.QueryInterface(Ci.nsIEditor153).insertText("Z");
  Assert.deepEqual(dirty52, [true], "52 listener saw the editor get dirty");
  Assert.deepEqual(dirty153, [true], "153 listener saw the editor get dirty");

  editor.removeDocumentStateListener(listener52);
  editor.removeDocumentStateListener153(listener153);
  editor.resetModificationCount();
  Assert.deepEqual(dirty52, [true]);
  Assert.deepEqual(dirty153, [true]);
});

add_task(function test_editing_session() {
  let { doc, editingSession } = createDesignModeEditor();
  let win = doc.defaultView;

  let session52 = editingSession.QueryInterface(Ci.nsIEditingSession);
  Assert.equal(typeof session52.setupEditorOnWindow, "function");
  Assert.equal(typeof session52.detachFromWindow, "function");
  Assert.equal(typeof session52.disableJSAndPlugins, "function");
  Assert.equal(session52.jsAndPluginsDisabled, false);
  Assert.ok(session52.windowIsEditable(win));
  Assert.equal(session52.editorStatus, Ci.nsIEditingSession.eEditorOK);

  let editor = session52.getEditorForWindow(win);
  Assert.ok(editor instanceof Ci.nsIEditor);

  Assert.ok(editingSession instanceof Ci.nsIEditingSession153);
  let session153 = editingSession.QueryInterface(Ci.nsIEditingSession153);
  Assert.equal(session153.getEditorForWindow(win), editor);
});
