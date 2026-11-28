/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

"use strict";

// nsITypeAheadFind is declared as in Firefox 52 (find, findAgain, DOM
// interface types); the find modes and WebIDL types live on
// nsITypeAheadFind153, which the same object implements.

const FIND_RESULTS = [
  Ci.nsITypeAheadFind.FIND_FOUND,
  Ci.nsITypeAheadFind.FIND_NOTFOUND,
  Ci.nsITypeAheadFind.FIND_WRAPPED,
  Ci.nsITypeAheadFind.FIND_PENDING,
];

add_task(function test_iids() {
  Assert.equal(
    Ci.nsITypeAheadFind.number,
    "{ae501e28-c57f-4692-ac74-410e1bed98b7}"
  );
  Assert.notEqual(Ci.nsITypeAheadFind153.number, Ci.nsITypeAheadFind.number);
  Assert.equal(Ci.nsITypeAheadFind.FIND_INITIAL, undefined);
  Assert.equal(Ci.nsITypeAheadFind153.FIND_NEXT, 1);
});

add_task(function test_find_52() {
  let browser = Services.appShell.createWindowlessBrowser(true);
  let doc = browser.document;
  doc.body.textContent = "hello world";

  let taf = Cc["@mozilla.org/typeaheadfind;1"].createInstance(
    Ci.nsITypeAheadFind
  );
  Assert.ok("findAgain" in taf);
  Assert.ok(!("find153" in taf));
  Assert.ok(!("matchDiacritics" in taf));

  taf.init(browser.docShell.QueryInterface(Ci.nsIDocShell));
  let result = taf.find("world", false);
  Assert.ok(FIND_RESULTS.includes(result));
  Assert.equal(taf.searchString, "world");
  if (result == Ci.nsITypeAheadFind.FIND_FOUND) {
    let range = taf.getFoundRange();
    Assert.equal(range.toString(), "world");
    Assert.ok(taf.isRangeVisible(range, false));
  }
  Assert.ok(FIND_RESULTS.includes(taf.findAgain(false, false)));
  Assert.equal(taf.foundLink, null);

  let taf153 = taf.QueryInterface(Ci.nsITypeAheadFind153);
  let result153 = taf153.find153(
    "hello",
    false,
    Ci.nsITypeAheadFind153.FIND_INITIAL,
    false
  );
  Assert.ok(FIND_RESULTS.includes(result153));
  Assert.equal(taf153.searchString, "hello");

  browser.close();
});
