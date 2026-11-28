/* Any copyright is dedicated to the Public Domain.
   http://creativecommons.org/publicdomain/zero/1.0/ */

"use strict";

// The spellchecking and transaction interfaces are declared as in Firefox 52;
// later additions live on the 153 twins, which the same objects implement.

const IIDS_52 = {
  mozIPersonalDictionary: "{7ef52eaf-b7e1-462b-87e2-5d1dbaca9048}",
  mozISpellCheckingEngine: "{8ba643a4-7ddc-4662-b976-7ec123843f10}",
  nsIEditorSpellCheck: "{a171c25f-e4a8-4d08-adef-b797e6377bdc}",
  nsIInlineSpellChecker: "{b7b7a77c-40c4-4196-b0b7-b0338243b3fe}",
  nsITransaction: "{58e330c1-7b48-11d2-98b9-00805f297d89}",
  nsITransactionManager: "{c77763df-0fb9-41a8-8074-8e882f605755}",
};

// The personal dictionary saves to the profile; without one addWord fails
// (in 52 as well).
do_get_profile();

add_task(function test_iids() {
  for (let [name, iid] of Object.entries(IIDS_52)) {
    Assert.equal(Ci[name].number.toLowerCase(), iid, `${name} has the 52 IID`);
    Assert.ok(Ci[name + "153"], `${name}153 exists`);
    Assert.notEqual(Ci[name + "153"].number.toLowerCase(), iid);
  }
  Assert.equal(Ci.nsIEditorSpellCheck.FILTERTYPE_NORMAL, undefined);
  Assert.equal(Ci.nsIEditorSpellCheck153.FILTERTYPE_NORMAL, 1);
});

add_task(function test_personal_dictionary() {
  const dict = Cc["@mozilla.org/spellchecker/personaldictionary;1"].getService(
    Ci.mozIPersonalDictionary
  );
  dict.addWord("xyzzyplugh", "en-US");
  Assert.ok(dict.check("xyzzyplugh", "en-US"));
  dict.removeWord("xyzzyplugh", "en-US");
  Assert.ok(!dict.check("xyzzyplugh", "en-US"));
  Assert.equal(typeof dict.addCorrection, "function");

  const dict153 = dict.QueryInterface(Ci.mozIPersonalDictionary153);
  dict153.addWord153("plughxyzzy");
  Assert.ok(dict153.check153("plughxyzzy"));
  dict153.removeWord153("plughxyzzy");
  Assert.ok(!dict153.check153("plughxyzzy"));
});

add_task(function test_spell_checking_engine() {
  const engine = Cc["@mozilla.org/spellchecker/engine;1"]
    .getService(Ci.mozISpellCheckingEngine);
  Assert.ok("dictionary" in engine);
  Assert.ok("language" in engine);
  // A fresh 52 wrapper lacks the 153 dictionaries attribute.
  Assert.ok(!("dictionaries" in engine));
  // 52's form fills two out parameters: the list and its length.
  const list = {};
  const count = {};
  engine.getDictionaryList(list, count);
  Assert.ok(Array.isArray(list.value));
  Assert.equal(list.value.length, count.value);

  const engine153 = engine.QueryInterface(Ci.mozISpellCheckingEngine153);
  Assert.ok(Array.isArray(engine153.getDictionaryList153()));
  Assert.equal(typeof engine153.addDictionary, "function");
});

add_task(function test_editor_spell_check() {
  // xpcshell's engine finds no dictionaries, and without one
  // getInlineSpellChecker fails (in 52 too); register the built-in ones the
  // 52 way.
  const engine = Cc["@mozilla.org/spellchecker/engine;1"].getService(
    Ci.mozISpellCheckingEngine
  );
  const dictDir = Services.dirsvc.get("GreD", Ci.nsIFile);
  dictDir.append("dictionaries");
  engine.addDirectory(dictDir);
  registerCleanupFunction(() => engine.removeDirectory(dictDir));

  const browser = Services.appShell.createWindowlessBrowser(false);
  registerCleanupFunction(() => browser.close());
  const doc = browser.document;
  doc.documentElement.innerHTML = "<body><p>hello</p></body>";
  doc.designMode = "on";
  const editor = browser.docShell.editingSession.getEditorForWindow(
    doc.defaultView
  );
  Assert.ok(
    editor.getInlineSpellChecker(true) instanceof Ci.nsIInlineSpellChecker
  );

  // 52 created editor spell checkers through this contract.
  const spellCheck = Cc[
    "@mozilla.org/editor/editorspellchecker;1"
  ].createInstance(Ci.nsIEditorSpellCheck);
  Assert.equal(typeof spellCheck.GetNextMisspelledWord, "function");
  Assert.equal(typeof spellCheck.setFilter, "function");
  Assert.equal(typeof spellCheck.GetPersonalDictionary, "function");
  // The class info lists both twins, so the 153 members are visible too.
  Assert.equal(typeof spellCheck.suggest, "function");
  Assert.equal(typeof spellCheck.getCurrentDictionaries, "function");
  Assert.equal(typeof spellCheck.GetSuggestedWord, "function");
  Assert.equal(typeof spellCheck.GetSuggestedWord153, "function");
  Assert.ok(spellCheck.canSpellCheck());
  spellCheck.InitSpellChecker(editor, false);
  const dictList = {};
  const dictCount = {};
  spellCheck.GetDictionaryList(dictList, dictCount);
  Assert.ok(dictList.value.includes("en-US"), dictList.value.join());
  Assert.equal(dictList.value.length, dictCount.value);

  const spellCheck153 = spellCheck.QueryInterface(Ci.nsIEditorSpellCheck153);
  Assert.ok(Array.isArray(spellCheck153.GetDictionaryList153()));
  Assert.equal(typeof spellCheck153.setCurrentDictionaries, "function");
});

add_task(function test_transaction_manager() {
  const txmgr = Cc["@mozilla.org/transactionmanager;1"].createInstance(
    Ci.nsITransactionManager
  );
  Assert.equal(typeof txmgr.getUndoList, "function");
  Assert.equal(typeof txmgr.AddListener, "function");

  let log = [];
  const txn = {
    QueryInterface: ChromeUtils.generateQI(["nsITransaction"]),
    doTransaction() {
      log.push("do");
    },
    undoTransaction() {
      log.push("undo");
    },
    redoTransaction() {
      log.push("redo");
    },
    isTransient: false,
    merge() {
      return false;
    },
  };
  txmgr.doTransaction(txn);
  Assert.equal(txmgr.numberOfUndoItems, 1);
  txmgr.undoTransaction();
  Assert.equal(txmgr.numberOfRedoItems, 1);
  txmgr.redoTransaction();
  Assert.deepEqual(log, ["do", "undo", "redo"]);
  Assert.ok(txmgr instanceof Ci.nsITransactionManager153);
});
