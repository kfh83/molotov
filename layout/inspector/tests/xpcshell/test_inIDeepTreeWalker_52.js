/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

"use strict";

// Firefox 52's inIDeepTreeWalker (init with whatToShow, nsIDOMNode members,
// whatToShow and filter) beside the later inIDeepTreeWalker153.

const SHOW_ALL = 0xffffffff;

function withDocument(aTest) {
  let browser = Services.appShell.createWindowlessBrowser(true);
  try {
    let doc = browser.document;
    let a = doc.createElement("p");
    a.id = "a";
    a.appendChild(doc.createElement("span")).id = "b";
    doc.body.appendChild(a);
    aTest(doc);
  } finally {
    browser.close();
  }
}

function newWalker(aIID) {
  return Cc["@mozilla.org/inspector/deep-tree-walker;1"].createInstance(aIID);
}

add_task(function test_iids() {
  Assert.equal(
    Ci.inIDeepTreeWalker.number,
    "{6657e8eb-b646-48e7-993e-cfa6e96415b4}"
  );
  Assert.notEqual(Ci.inIDeepTreeWalker153.number, Ci.inIDeepTreeWalker.number);
});

add_task(function test_52_walker() {
  withDocument(doc => {
    let walker = newWalker(Ci.inIDeepTreeWalker);
    // A fresh 52 wrapper has the 52 members only.
    Assert.equal(typeof walker.init153, "undefined");
    Assert.ok("whatToShow" in walker);
    Assert.ok("filter" in walker);

    Assert.throws(() => walker.init(doc.body), /Not enough arguments/);
    Assert.throws(() => walker.init(null, SHOW_ALL), /NS_ERROR_ILLEGAL_VALUE/);

    walker.init(doc.body, SHOW_ALL);
    Assert.equal(walker.whatToShow, SHOW_ALL);
    Assert.throws(() => walker.filter, /NS_ERROR_NOT_IMPLEMENTED/);
    Assert.equal(walker.root, doc.body);
    Assert.equal(walker.currentNode, doc.body);

    let a = doc.getElementById("a");
    let b = doc.getElementById("b");
    Assert.equal(walker.firstChild(), a);
    Assert.equal(walker.currentNode, a);
    Assert.equal(walker.nextNode(), b);
    Assert.equal(walker.parentNode(), a);
    walker.currentNode = b;
    Assert.equal(walker.currentNode, b);
    Assert.equal(walker.previousNode(), a);

    // The same object answers the 153 twin.
    let walker153 = walker.QueryInterface(Ci.inIDeepTreeWalker153);
    walker153.init153(a);
    Assert.equal(walker153.root, a);
    Assert.equal(walker153.firstChild(), b);
  });
});

add_task(function test_153_walker() {
  withDocument(doc => {
    let walker = newWalker(Ci.inIDeepTreeWalker153);
    Assert.equal(typeof walker.whatToShow, "undefined");
    Assert.equal(typeof walker.filter, "undefined");
    walker.showSubDocuments = true;
    walker.init153(doc.body);
    Assert.equal(walker.root, doc.body);
    Assert.equal(walker.nextNode(), doc.getElementById("a"));
  });
});
