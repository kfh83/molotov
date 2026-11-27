// nsIWeakReference is declared as in Firefox 52 (scriptable, not
// builtinclass); the later declaration lives on nsIWeakReference153, which
// native weak references also implement.

Cu.importGlobalProperties(["DOMParser"]);

function makeObserver() {
  return {
    QueryInterface: ChromeUtils.generateQI([
      "nsIObserver",
      "nsISupportsWeakReference",
    ]),
    observe() {},
    get wrappedJSObject() {
      return this;
    },
  };
}

function checkNativeWeakReference(weak, iid, check) {
  const weak52 = weak.QueryInterface(Ci.nsIWeakReference);
  const weak153 = weak.QueryInterface(Ci.nsIWeakReference153);
  check(weak52.QueryReferent(iid));
  check(weak153.QueryReferent(iid));
}

add_task(function test_iids() {
  Assert.equal(
    Ci.nsIWeakReference.number,
    "{9188bc85-f92e-11d2-81ef-0060083a0bcf}"
  );
  Assert.notEqual(Ci.nsIWeakReference153.number, Ci.nsIWeakReference.number);
});

add_task(function test_get_weak_reference() {
  const factory = Services.prefs.QueryInterface(Ci.nsISupportsWeakReference);
  Services.prefs.setIntPref("test.weakref52", 52);
  checkNativeWeakReference(factory.GetWeakReference(), Ci.nsIPrefBranch, p =>
    Assert.equal(p.getIntPref("test.weakref52"), 52)
  );
});

add_task(function test_node_weak_reference() {
  const doc = new DOMParser().parseFromString("<p/>", "text/html");
  const arr = Cc["@mozilla.org/array;1"].createInstance(Ci.nsIMutableArray);
  arr.appendElement(doc.body, true);
  checkNativeWeakReference(
    arr.queryElementAt(0, Ci.nsISupports),
    Ci.nsISupports,
    node => Assert.equal(node, doc.body)
  );
});

add_task(function test_wrapped_js_weak_reference() {
  const observer = makeObserver();
  const arr = Cc["@mozilla.org/array;1"].createInstance(Ci.nsIMutableArray);
  arr.appendElement(observer, true);
  const weak = arr.queryElementAt(0, Ci.nsIWeakReference153);
  Assert.equal(weak.QueryReferent(Ci.nsIObserver).wrappedJSObject, observer);
  Assert.equal(
    weak
      .QueryInterface(Ci.nsIWeakReference)
      .QueryReferent(Ci.nsIObserver).wrappedJSObject,
    observer
  );
});

add_task(function test_cu_get_weak_reference() {
  // The xpcIJSWeakReference resolves through the native nsIWeakReference.
  const observer = makeObserver();
  Assert.equal(Cu.getWeakReference(observer).get().wrappedJSObject, observer);
});

add_task(function test_js_implemented_weak_reference() {
  const observer = makeObserver();
  const jsWeak = {
    QueryInterface: ChromeUtils.generateQI(["nsIWeakReference"]),
    QueryReferent(iid) {
      return observer.QueryInterface(iid);
    },
    get wrappedJSObject() {
      return this;
    },
  };
  const arr = Cc["@mozilla.org/array;1"].createInstance(Ci.nsIMutableArray);
  arr.appendElement(jsWeak, false);
  const back = arr.queryElementAt(0, Ci.nsIWeakReference);
  Assert.equal(back.wrappedJSObject, jsWeak);
  Assert.equal(back.QueryReferent(Ci.nsIObserver).wrappedJSObject, observer);
  Assert.throws(
    () => arr.queryElementAt(0, Ci.nsIWeakReference153),
    /NS_NOINTERFACE/
  );
});
