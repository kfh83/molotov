/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

"use strict";

// Firefox 52's session history interfaces: the entry answers nsISHContainer
// and nsISHEntryInternal, the history nsISHistoryInternal, whose transactions
// walk the history's entries. Grouped session history is gone; its
// interfaces only exist.

const { XPCShellContentUtils } = ChromeUtils.importESModule(
  "resource://testing-common/XPCShellContentUtils.sys.mjs"
);

XPCShellContentUtils.init(this);

const server = XPCShellContentUtils.createHttpServer({
  hosts: ["example.com"],
});
server.registerPathHandler("/", (request, response) => {
  response.setHeader("Content-Type", "text/html");
  response.write("<!DOCTYPE html>");
});

function newEntry(spec) {
  let entry = Cc["@mozilla.org/browser/session-history-entry;1"].createInstance(
    Ci.nsISHEntry
  );
  entry.setURI(Services.io.newURI(spec));
  return entry;
}

add_task(function test_iids() {
  for (let [name, iid] of [
    ["nsISHContainer", "{67dd0357-8372-4122-bff6-217435e8b7e4}"],
    ["nsISHEntryInternal", "{bb66ac35-253b-471f-a317-3ece940f04c5}"],
    ["nsISHTransaction", "{2edf705f-d252-4971-9f09-71dd0f760dc6}"],
    ["nsISHistoryInternal", "{3dfb2f54-378d-4d3c-a9f9-95dd2673248c}"],
    ["nsIPartialSHistory", "{5cd75e28-838c-4a0a-972e-6005f736ef7a}"],
    ["nsIGroupedSHistory", "{813e498d-73a8-449a-be09-6187e62c5352}"],
    ["nsIPartialSHistoryListener", "{be0cd2b6-6f03-4366-9fe2-184c914ff3df}"],
  ]) {
    Assert.equal(Ci[name].number, iid, name);
  }
});

add_task(function test_container() {
  let parent = newEntry("http://example.com/parent");
  Assert.ok(parent instanceof Ci.nsISHContainer);
  Assert.ok(parent instanceof Ci.nsISHEntryInternal);
  let container = parent.QueryInterface(Ci.nsISHContainer);
  Assert.equal(container.childCount, 0);

  let a = newEntry("http://example.com/a");
  let b = newEntry("http://example.com/b");
  container.AddChild(a, 0);
  container.AddChild(b, 1);
  Assert.equal(container.childCount, 2);
  Assert.equal(container.GetChildAt(0), a);
  Assert.equal(
    container.GetChildAt(1).QueryInterface(Ci.nsISHEntry).URI.spec,
    "http://example.com/b"
  );
  Assert.equal(container.GetChildAt(5), null);

  container.RemoveChild(a);
  Assert.equal(container.GetChildAt(0), null);
  Assert.equal(container.GetChildAt(1), b);

  let internal = parent.QueryInterface(Ci.nsISHEntryInternal);
  internal.lastTouched = 42;
  Assert.equal(internal.lastTouched, 42);
});

add_task(async function test_history_internal() {
  Services.prefs.setBoolPref("dom.security.https_first", false);
  registerCleanupFunction(() =>
    Services.prefs.clearUserPref("dom.security.https_first")
  );

  let page = await XPCShellContentUtils.loadContentPage(
    "http://example.com/?a",
    { remote: true }
  );
  let sh = page.browsingContext.sessionHistory;
  Assert.ok(sh instanceof Ci.nsISHistoryInternal);
  let internal = sh.QueryInterface(Ci.nsISHistoryInternal);
  Assert.equal(sh.count, 1);

  // A non-persistent entry is replaced by the next one added.
  internal.addEntry(newEntry("http://example.com/?b"), false);
  Assert.equal(sh.count, 2);
  internal.addEntry(newEntry("http://example.com/?c"), true);
  Assert.equal(sh.count, 2);
  internal.addEntry(newEntry("http://example.com/?d"), false);
  Assert.equal(sh.count, 3);

  let walked = [];
  let last = null;
  for (let txn = internal.rootTransaction; txn; txn = txn.next) {
    Assert.ok(txn instanceof Ci.nsISHTransaction);
    walked.push([txn.sHEntry.URI.spec, txn.persist]);
    last = txn;
  }
  Assert.deepEqual(walked, [
    ["http://example.com/?a", true],
    ["http://example.com/?c", true],
    ["http://example.com/?d", false],
  ]);
  Assert.equal(last.prev.sHEntry.URI.spec, "http://example.com/?c");
  Assert.equal(internal.rootTransaction.prev, null);

  last.persist = true;
  Assert.ok(last.persist);
  Assert.throws(() => last.next = null, /NS_ERROR_NOT_IMPLEMENTED/);

  internal.replaceEntry(1, newEntry("http://example.com/?e"));
  Assert.equal(
    sh.getEntryAtIndex(1, false).URI.spec,
    "http://example.com/?e"
  );

  let reloads = [];
  let listener = {
    QueryInterface: ChromeUtils.generateQI([
      "nsISHistoryListener",
      "nsISupportsWeakReference",
    ]),
    OnHistoryReload(uri, flags) {
      reloads.push([uri.spec, flags]);
      return false;
    },
  };
  sh.addSHistoryListener(listener);
  Assert.equal(
    internal.notifyOnHistoryReload(Services.io.newURI("http://example.com/?r"), 2),
    false
  );
  Assert.deepEqual(reloads, [["http://example.com/?r", 2]]);
  sh.removeSHistoryListener(listener);

  internal.evictAllContentViewers();
  internal.evictOutOfRangeContentViewers(sh.index);

  await page.close();
});
