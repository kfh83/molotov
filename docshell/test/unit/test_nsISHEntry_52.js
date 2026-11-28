/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

"use strict";

// nsISHEntry and nsIBFCacheEntry are declared as in Firefox 52; the later
// declarations are nsISHEntry153 and nsIBFCacheEntry153, which the same
// objects implement.

function newEntry() {
  return Cc["@mozilla.org/browser/session-history-entry;1"].createInstance(
    Ci.nsISHEntry
  );
}

add_task(function test_iids_and_members() {
  Assert.equal(Ci.nsISHEntry.number, "{0dad26b8-a259-42c7-93f1-2fa7fc076e45}");
  Assert.equal(
    Ci.nsIBFCacheEntry.number,
    "{a576060e-c7df-4d81-aa8c-5b52bd6ad25d}"
  );
  Assert.notEqual(Ci.nsISHEntry153.number, Ci.nsISHEntry.number);
  Assert.notEqual(Ci.nsIBFCacheEntry153.number, Ci.nsIBFCacheEntry.number);
  // A fresh entry shows the 52 members; the 153 members whose script names
  // clash carry a 153 suffix.
  let entry = newEntry();
  for (let name of [
    "setURI",
    "setTitle",
    "referrerURI",
    "referrerPolicy",
    "contentViewer",
    "windowState",
    "addChildShell",
    "childShellAt",
    "clearChildShells",
    "refreshURIList",
    "syncPresentationState",
    "expirationStatus",
    "getAnyContentViewer",
    "BFCacheEntry",
    "abandonBFCacheEntry",
    "title153",
    "parent153",
    "cacheKey153",
    "docshellID153",
    "clone153",
    "adoptBFCacheEntry153",
    "sharesDocumentWith153",
  ]) {
    Assert.ok(name in entry, name);
  }
});

add_task(function test_52_behavior() {
  let entry = newEntry();
  Assert.ok(entry instanceof Ci.nsISHEntry153);

  let uri = Services.io.newURI("http://example.com/a");
  entry.setURI(uri);
  Assert.equal(entry.URI.spec, uri.spec);

  // 52 reports the URI as the title of an untitled entry.
  Assert.equal(entry.title, uri.spec);
  Assert.equal(entry.title153, "");
  entry.setTitle("A");
  Assert.equal(entry.title, "A");
  Assert.equal(entry.title153, "A");

  // cacheKey is an nsISupportsPRUint32 in 52 and an integer in 153.
  Assert.equal(entry.cacheKey, null);
  let key = Cc["@mozilla.org/supports-PRUint32;1"].createInstance(
    Ci.nsISupportsPRUint32
  );
  key.data = 7;
  entry.cacheKey = key;
  Assert.equal(entry.cacheKey.QueryInterface(Ci.nsISupportsPRUint32).data, 7);
  Assert.equal(entry.cacheKey153, 7);

  // docshellID is a number in 52; it round-trips through the 153 nsID.
  entry.docshellID = 0x123456789;
  Assert.equal(entry.docshellID, 0x123456789);
  Assert.ok(entry.docshellID153.toString().startsWith("{"));

  // Referrer through the 153 referrerInfo.
  let referrer = Services.io.newURI("http://example.org/");
  entry.referrerURI = referrer;
  entry.referrerPolicy = Ci.nsIHttpChannel.REFERRER_POLICY_ORIGIN;
  Assert.equal(entry.referrerURI.spec, referrer.spec);
  Assert.equal(entry.referrerPolicy, Ci.nsIHttpChannel.REFERRER_POLICY_ORIGIN);
  Assert.equal(
    entry.QueryInterface(Ci.nsISHEntry153).referrerInfo.originalReferrer.spec,
    referrer.spec
  );

  entry.expirationStatus = true;
  Assert.ok(entry.expirationStatus);

  // Presentation state round-trips and syncPresentationState drops it
  // without a content viewer.
  let state = { QueryInterface: ChromeUtils.generateQI([]) };
  entry.windowState = state;
  // XPConnect hands a JS object back from native code double wrapped.
  Assert.equal(entry.windowState.wrappedJSObject, state);
  entry.syncPresentationState();
  Assert.equal(entry.windowState, null);
  Assert.equal(entry.childShellAt(0), null);

  // The BFCache entry is shared by entries that share the document.
  let bfcache = entry.BFCacheEntry;
  Assert.ok(bfcache instanceof Ci.nsIBFCacheEntry);
  Assert.ok(bfcache instanceof Ci.nsIBFCacheEntry153);
  Assert.equal(bfcache.ID, entry.QueryInterface(Ci.nsISHEntry153).bfcacheID);
  let other = newEntry();
  Assert.ok(!entry.sharesDocumentWith(other));
  other.adoptBFCacheEntry(entry);
  Assert.ok(entry.sharesDocumentWith(other));
  Assert.ok(entry.sharesDocumentWith153(other));
  Assert.equal(other.BFCacheEntry, bfcache);
  other.abandonBFCacheEntry();
  Assert.ok(!entry.sharesDocumentWith(other));

  // clone() returns a 52 entry; clone153() the 153 one.
  let copy = entry.clone();
  Assert.ok(copy instanceof Ci.nsISHEntry);
  Assert.equal(copy.URI.spec, uri.spec);
  Assert.ok(entry.clone153() instanceof Ci.nsISHEntry153);

  // parent / parent153.
  copy.parent = entry;
  Assert.equal(copy.parent, entry);
  Assert.equal(copy.parent153, entry);
});
