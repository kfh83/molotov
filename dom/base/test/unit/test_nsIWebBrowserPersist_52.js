// nsIWebBrowserPersist and nsIWebBrowserPersistDocument are declared as in
// Firefox 52; later members live on the *153 twins, which the same objects
// implement.

function run_test() {
  Assert.equal(
    Ci.nsIWebBrowserPersist.number,
    "{8cd752a4-60b1-42c3-a819-65c7a1138a28}"
  );
  Assert.equal(
    Ci.nsIWebBrowserPersistDocument.number,
    "{74aa4918-5d15-46b6-9ccf-74f9696d721d}"
  );
  Assert.equal(
    Ci.nsIWebBrowserPersistResourceVisitor.number,
    "{8ce37706-b7d3-481a-be68-54f174fc0d0a}"
  );
  for (const name of [
    "nsIWebBrowserPersist",
    "nsIWebBrowserPersistDocument",
    "nsIWebBrowserPersistResourceVisitor",
  ]) {
    Assert.notEqual(Ci[name + "153"].number, Ci[name].number, name);
  }

  const persist = Cc[
    "@mozilla.org/embedding/browser/nsWebBrowserPersist;1"
  ].createInstance(Ci.nsIWebBrowserPersist);
  Assert.ok("saveURI" in persist);
  Assert.ok("savePrivacyAwareURI" in persist);
  Assert.ok(!("saveURI153" in persist));

  const persist153 = persist.QueryInterface(Ci.nsIWebBrowserPersist153);
  Assert.ok("saveURI153" in persist153);
  persist153.persistFlags = Ci.nsIWebBrowserPersist.PERSIST_FLAGS_NO_CONVERSION;
  Assert.equal(
    persist.persistFlags,
    Ci.nsIWebBrowserPersist.PERSIST_FLAGS_NO_CONVERSION
  );
  // 52's getter reports PERSIST_STATE_SAVING while the object's single save
  // has not started (mFirstAndOnlyUse), so a fresh object is not READY.
  Assert.equal(
    persist153.currentState,
    Ci.nsIWebBrowserPersist.PERSIST_STATE_SAVING
  );
  Assert.equal(persist.currentState, persist153.currentState);
}
