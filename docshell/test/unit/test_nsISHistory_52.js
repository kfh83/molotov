/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

"use strict";

// nsISHistory and nsISHistoryListener are declared as in Firefox 52; the
// later declarations are nsISHistory153 and nsISHistoryListener153. The
// session history object implements both history interfaces, and a listener
// that implements only the 52 interface is told about navigations with 52
// arguments and can cancel them.

const { XPCShellContentUtils } = ChromeUtils.importESModule(
  "resource://testing-common/XPCShellContentUtils.sys.mjs"
);
const { TestUtils } = ChromeUtils.importESModule(
  "resource://testing-common/TestUtils.sys.mjs"
);

XPCShellContentUtils.init(this);

const server = XPCShellContentUtils.createHttpServer({
  hosts: ["example.com"],
});
server.registerPathHandler("/", (request, response) => {
  response.setHeader("Content-Type", "text/html");
  response.write(`<!DOCTYPE html><title>${request.queryString}</title>`);
});

function listener52(calls, { cancelGoBack = false } = {}) {
  return {
    QueryInterface: ChromeUtils.generateQI([
      "nsISHistoryListener",
      "nsISupportsWeakReference",
    ]),
    OnHistoryNewEntry(uri, oldIndex) {
      calls.push(["new", uri.spec, oldIndex]);
    },
    OnHistoryGoBack(uri) {
      calls.push(["back", uri.spec]);
      return !cancelGoBack;
    },
    OnHistoryGoForward(uri) {
      calls.push(["forward", uri.spec]);
      return true;
    },
    OnHistoryReload(uri, flags) {
      calls.push(["reload", uri.spec, flags]);
      return true;
    },
    OnHistoryGotoIndex(index, uri) {
      calls.push(["goto", index, uri.spec]);
      return true;
    },
    OnHistoryPurge(count) {
      calls.push(["purge", count]);
      return false;
    },
    OnHistoryReplaceEntry(index) {
      calls.push(["replace", index]);
    },
    OnLengthChange(count) {
      calls.push(["length", count]);
    },
  };
}

add_task(async function test_52_history() {
  Assert.equal(Ci.nsISHistory.number, "{7b807041-e60a-4384-935f-af3061d8b815}");
  Assert.equal(
    Ci.nsISHistoryListener.number,
    "{125c0833-746a-400e-9b89-d2d18545c08a}"
  );
  Assert.notEqual(Ci.nsISHistory153.number, Ci.nsISHistory.number);
  Assert.notEqual(
    Ci.nsISHistoryListener153.number,
    Ci.nsISHistoryListener.number
  );

  // httpd.js serves no https; HTTPS-First would upgrade and downgrade loads.
  Services.prefs.setBoolPref("dom.security.https_first", false);
  registerCleanupFunction(() =>
    Services.prefs.clearUserPref("dom.security.https_first")
  );

  let page = await XPCShellContentUtils.loadContentPage(
    "http://example.com/?a",
    { remote: true }
  );
  let sh = page.browsingContext.sessionHistory;
  Assert.ok(sh instanceof Ci.nsISHistory);
  Assert.ok(sh instanceof Ci.nsISHistory153);

  // 52 members on the same object.
  for (let name of [
    "isPartial",
    "globalCount",
    "globalIndexOffset",
    "maxLength",
    "PurgeHistory",
    "SHistoryEnumerator",
    "setPartialSHistoryListener",
    "getIndexOfEntry",
    "getEntryAtIndex153",
    "addSHistoryListener153",
    "removeSHistoryListener153",
  ]) {
    Assert.ok(name in sh, name);
  }
  Assert.equal(sh.isPartial, false);
  Assert.equal(sh.globalIndexOffset, 0);

  let calls = [];
  let listener = listener52(calls, { cancelGoBack: true });
  sh.addSHistoryListener(listener);

  await page.loadURL("http://example.com/?b");
  Assert.equal(sh.count, 2);
  Assert.equal(sh.globalCount, 2);
  Assert.deepEqual(calls.slice(0, 2), [
    ["new", "http://example.com/?b", 0],
    ["length", 2],
  ]);

  // getEntryAtIndex(index, modifyIndex) and the enumerator give 52 entries.
  let first = sh.getEntryAtIndex(0, false);
  Assert.ok(first instanceof Ci.nsISHEntry);
  Assert.equal(first.URI.spec, "http://example.com/?a");
  Assert.equal(sh.getIndexOfEntry(first), 0);
  Assert.equal(sh.getEntryAtIndex153(0), first);
  let specs = [];
  for (let entry of sh.SHistoryEnumerator) {
    specs.push(entry.QueryInterface(Ci.nsISHEntry).URI.spec);
  }
  Assert.deepEqual(specs, ["http://example.com/?a", "http://example.com/?b"]);

  // A 52 listener cancels going back. 153 history navigation is reachable
  // from script only through the browsing context (52's nsSHistory also
  // implemented nsIWebNavigation; 153's doesn't), and the request reaches the
  // parent's history after a round trip through the content process.
  calls.length = 0;
  page.browsingContext.goBack();
  await TestUtils.waitForCondition(() => calls.length, "52 listener called");
  Assert.deepEqual(calls, [["back", "http://example.com/?a"]]);
  Assert.equal(sh.index, 1);

  // And vetoes purges, as in 52 (a success code, so no exception).
  calls.length = 0;
  sh.PurgeHistory(1);
  Assert.equal(sh.count, 2);
  Assert.deepEqual(calls, [["purge", 1]]);

  // Listeners are kept once whichever interface added them.
  sh.removeSHistoryListener(listener);
  calls.length = 0;
  sh.maxLength = sh.maxLength;
  Assert.deepEqual(calls, []);

  // 153 listeners use the 153 twin.
  let calls153 = [];
  let listener153 = {
    QueryInterface: ChromeUtils.generateQI([
      "nsISHistoryListener153",
      "nsISupportsWeakReference",
    ]),
    OnHistoryPurge(count) {
      calls153.push(["purge", count]);
    },
  };
  sh.addSHistoryListener153(listener153);
  sh.purgeHistory(1);
  Assert.deepEqual(calls153, [["purge", 1]]);
  Assert.equal(sh.count, 1);
  sh.removeSHistoryListener153(listener153);

  await page.close();
});
