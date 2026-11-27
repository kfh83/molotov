// nsIArray, nsIArrayExtensions and nsIMutableArray are declared as in
// Firefox 52 (weak arguments, argumentless enumerate). The later declarations
// live on the 153-suffixed interfaces, which the same arrays implement.

const MutableArray = Components.Constructor(
  "@mozilla.org/array;1",
  "nsIMutableArray"
);
const SupportsString = Components.Constructor(
  "@mozilla.org/supports-string;1",
  "nsISupportsString"
);

function str(data) {
  const s = new SupportsString();
  s.data = data;
  return s;
}

function contents(arr) {
  const result = [];
  for (let i = 0; i < arr.length; i++) {
    result.push(arr.queryElementAt(i, Ci.nsISupportsString).data);
  }
  return result;
}

add_task(function test_iids() {
  Assert.equal(Ci.nsIArray.number, "{114744d9-c369-456e-b55a-52fe52880d2d}");
  Assert.equal(
    Ci.nsIArrayExtensions.number,
    "{261d442e-050c-453d-8aaa-b3f23bcc528b}"
  );
  Assert.equal(
    Ci.nsIMutableArray.number,
    "{af059da0-c85b-40ec-af07-ae4bfdc192cc}"
  );
  for (const name of ["nsIArray", "nsIArrayExtensions", "nsIMutableArray"]) {
    Assert.notEqual(Ci[name + "153"].number, Ci[name].number, name);
  }
});

add_task(function test_52_shape() {
  const arr = new MutableArray();
  for (const name of [
    "appendElement153",
    "insertElementAt153",
    "replaceElementAt153",
    "enumerate153",
  ]) {
    Assert.ok(!(name in arr), `${name} is 153-only`);
  }
  Assert.throws(
    () => arr.appendElement(str("a")),
    e => e.result == Cr.NS_ERROR_XPC_NOT_ENOUGH_ARGS,
    "the 52 appendElement requires the weak argument"
  );

  arr.appendElement(str("b"), false);
  arr.insertElementAt(str("a"), 0, false);
  arr.appendElement(str("x"), false);
  arr.replaceElementAt(str("c"), 2, false);
  Assert.deepEqual(contents(arr), ["a", "b", "c"]);
  Assert.equal(arr.Count(), 3);
  Assert.equal(
    arr.GetElementAt(1).QueryInterface(Ci.nsISupportsString).data,
    "b"
  );

  const values = [];
  for (const s of arr.enumerate()) {
    values.push(s.QueryInterface(Ci.nsISupportsString).data);
  }
  Assert.deepEqual(values, ["a", "b", "c"]);

  const e = arr.enumerate();
  Assert.ok(e.hasMoreElements());
  Assert.equal(e.getNext().QueryInterface(Ci.nsISupportsString).data, "a");
});

add_task(function test_52_weak_elements() {
  const arr = new MutableArray();
  // JS objects come back from XPCOM double-wrapped (as in 52), so the
  // observer exposes itself through wrappedJSObject.
  const observer = {
    QueryInterface: ChromeUtils.generateQI([
      "nsIObserver",
      "nsISupportsWeakReference",
    ]),
    observe() {},
    get wrappedJSObject() {
      return this;
    },
  };
  arr.appendElement(observer, true);
  arr.insertElementAt(observer, 0, true);
  arr.replaceElementAt(observer, 1, true);
  Assert.equal(arr.length, 2);
  for (let i = 0; i < arr.length; i++) {
    const weak = arr.queryElementAt(i, Ci.nsIWeakReference);
    Assert.equal(weak.QueryReferent(Ci.nsIObserver).wrappedJSObject, observer);
  }
});

add_task(function test_153_twin() {
  const arr = Cc["@mozilla.org/array;1"].createInstance(
    Ci.nsIMutableArray153
  );
  Assert.ok(arr instanceof Ci.nsIArray153);
  Assert.ok(arr instanceof Ci.nsIArrayExtensions153);
  arr.appendElement153(str("b"));
  arr.insertElementAt153(str("a"), 0);
  arr.appendElement153(str("x"));
  arr.replaceElementAt153(str("c"), 2);
  arr.appendElement153(str("d"));
  arr.removeElementAt(3);
  Assert.deepEqual(contents(arr), ["a", "b", "c"]);

  Assert.deepEqual(
    Array.from(arr.enumerate153(Ci.nsISupportsString), s => s.data),
    ["a", "b", "c"]
  );

  const as52 = arr.QueryInterface(Ci.nsIMutableArray);
  as52.appendElement(str("d"), false);
  Assert.equal(as52.length, 4);
  arr.clear();
  Assert.equal(arr.length, 0);
});
