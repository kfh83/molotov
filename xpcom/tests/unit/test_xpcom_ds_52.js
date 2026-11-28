// Firefox 52 xpcom/ds and xpcom/io interfaces 153 removed: nsIAtom and the
// atom service, nsISupportsArray with nsICollection and nsIEnumerator,
// nsIHashable, nsISupportsVoid and nsISearchableInputStream.

function test_iids() {
  const iids = {
    nsIAtom: "{8b8c11d4-3ed5-4079-8974-73c7576cdb34}",
    nsIAtomService: "{9c1f50b9-f9eb-42d4-a8cb-2c7600aeb241}",
    nsIEnumerator: "{ad385286-cbc4-11d2-8cca-0060b0fc14a3}",
    nsICollection: "{83b6019c-cbc4-11d2-8cca-0060b0fc14a3}",
    nsISupportsArray: "{241addc8-3608-4e73-8083-2fd6fa09eba2}",
    nsIHashable: "{17e595fa-b57a-4933-bd0f-b1812e8ab188}",
    nsISupportsVoid: "{464484f0-568d-11d3-baf8-00805f8a5dd7}",
    nsISearchableInputStream: "{8c39ef62-f7c9-11d4-98f5-001083010e9b}",
  };
  for (const [name, iid] of Object.entries(iids)) {
    Assert.equal(Ci[name].number, iid, name);
  }
  // nsIBidirectionalEnumerator is not scriptable.
  Assert.ok(!("nsIBidirectionalEnumerator" in Ci));
}

function test_atoms() {
  const atomService = Cc["@mozilla.org/atom-service;1"].getService(
    Ci.nsIAtomService
  );
  const dynamic = atomService.getAtom("molotov-test-atom");
  Assert.ok(dynamic instanceof Ci.nsIAtom);
  Assert.equal(dynamic.toString(), "molotov-test-atom");
  Assert.ok(dynamic.equals("molotov-test-atom"));
  Assert.ok(!dynamic.equals("other"));
  Assert.ok(!("toUTF8String" in dynamic));
  Assert.ok(!("SizeOfIncludingThis" in dynamic));
  Assert.equal(atomService.getAtom("molotov-test-atom"), dynamic);

  const stat = atomService.getAtom("div");
  Assert.equal(stat.toString(), "div");
  Assert.ok(stat.equals("div"));
  Assert.notEqual(stat, dynamic);
}

function supportsString(value) {
  const str = Cc["@mozilla.org/supports-string;1"].createInstance(
    Ci.nsISupportsString
  );
  str.data = value;
  return str;
}

function test_supports_array() {
  const array = Cc["@mozilla.org/supports-array;1"].createInstance(
    Ci.nsISupportsArray
  );
  Assert.ok(array instanceof Ci.nsICollection);
  Assert.ok(array instanceof Ci.nsISerializable);
  Assert.ok(array instanceof Ci.nsIArray);

  const a = supportsString("a");
  const b = supportsString("b");
  array.AppendElement(a);
  array.AppendElement(b);
  Assert.equal(array.Count(), 2);
  Assert.equal(
    array.GetElementAt(1).QueryInterface(Ci.nsISupportsString).data,
    "b"
  );
  Assert.equal(array.QueryElementAt(0, Ci.nsISupportsString).data, "a");
  Assert.equal(array.GetIndexOf(b), 1);
  Assert.equal(array.GetIndexOf(supportsString("c")), -1);
  Assert.ok(!("IndexOf" in array.QueryInterface(Ci.nsISupportsArray)));

  const e = array.Enumerate();
  Assert.ok(e instanceof Ci.nsIEnumerator);
  e.first();
  Assert.equal(e.currentItem().QueryInterface(Ci.nsISupportsString).data, "a");
  e.next();
  Assert.equal(e.currentItem().QueryInterface(Ci.nsISupportsString).data, "b");
  Assert.throws(() => e.next(), /NS_ERROR_FAILURE/);

  const clone = array.clone();
  Assert.equal(clone.Count(), 2);
  clone.SetElementAt(0, b);
  Assert.equal(clone.GetIndexOf(b), 0);
  clone.RemoveElement(b);
  Assert.equal(clone.Count(), 1);
  clone.DeleteElementAt(0);
  Assert.equal(clone.Count(), 0);
  Assert.equal(array.Count(), 2);

  const asArray = array.QueryInterface(Ci.nsIArray);
  Assert.equal(asArray.length, 2);
  Assert.equal(asArray.indexOf(0, b), 1);
  const items = [];
  const simple = asArray.enumerate();
  while (simple.hasMoreElements()) {
    items.push(simple.getNext().QueryInterface(Ci.nsISupportsString).data);
  }
  Assert.deepEqual(items, ["a", "b"]);

  array.Clear();
  Assert.equal(array.Count(), 0);
}

function test_hashable() {
  const file = Services.dirsvc.get("TmpD", Ci.nsIFile);
  const other = file.clone();
  const hashable = file.QueryInterface(Ci.nsIHashable);
  const otherHashable = other.QueryInterface(Ci.nsIHashable);
  Assert.equal(hashable.hashCode, otherHashable.hashCode);
  Assert.ok(hashable.equals(otherHashable));
  other.append("molotov-hashable");
  Assert.ok(!hashable.equals(otherHashable));
}

function test_supports_void() {
  const v = Cc["@mozilla.org/supports-void;1"].createInstance(
    Ci.nsISupportsVoid
  );
  Assert.equal(v.type, Ci.nsISupportsPrimitive.TYPE_VOID);
  Assert.equal(v.toString(), "[raw data]");
  Assert.ok(!("data" in v));
  Assert.ok(v instanceof Ci.nsISupportsPrimitive);
}

function test_searchable_pipe() {
  const pipe = Cc["@mozilla.org/pipe;1"].createInstance(Ci.nsIPipe);
  pipe.init(false, false, 4, 0);
  const text = "hello world";
  pipe.outputStream.write(text, text.length);
  const input = pipe.inputStream.QueryInterface(Ci.nsISearchableInputStream);

  const found = {};
  const offset = {};
  input.search("world", false, found, offset);
  Assert.ok(found.value);
  Assert.equal(offset.value, 6);

  input.search("WORLD", true, found, offset);
  Assert.ok(found.value);
  Assert.equal(offset.value, 6);

  input.search("WORLD", false, found, offset);
  Assert.ok(!found.value);

  input.search("xyz", false, found, offset);
  Assert.ok(!found.value);
  Assert.equal(offset.value, text.length - 3 + 1);
}

function run_test() {
  test_iids();
  test_atoms();
  test_supports_array();
  test_hashable();
  test_supports_void();
  test_searchable_pipe();
}
