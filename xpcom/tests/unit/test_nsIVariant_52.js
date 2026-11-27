// nsIVariant and nsIWritableVariant are declared as in Firefox 52 (with the
// DOMString accessors and a [noscript] dataType getter). The later
// declarations live on nsIVariant153 and nsIWritableVariant153, which the same
// variants implement.

const Variant = Components.Constructor(
  "@mozilla.org/variant;1",
  "nsIWritableVariant"
);

// Hands a native variant back to JS through an iid_is nsIVariant result, which
// XPConnect converts to a JS value by reading the variant's data type.
function variantValue(variant) {
  const arr = Cc["@mozilla.org/array;1"].createInstance(Ci.nsIMutableArray);
  arr.appendElement(variant, false);
  return arr.queryElementAt(0, Ci.nsIVariant);
}

add_task(function test_iids() {
  Assert.equal(
    Ci.nsIVariant.number,
    "{81e4c2de-acac-4ad6-901a-b5fb1b851a0d}"
  );
  Assert.equal(
    Ci.nsIWritableVariant.number,
    "{5586a590-8c82-11d5-90f3-0010a4e73d9a}"
  );
  Assert.notEqual(Ci.nsIVariant153.number, Ci.nsIVariant.number);
  Assert.notEqual(
    Ci.nsIWritableVariant153.number,
    Ci.nsIWritableVariant.number
  );
});

add_task(function test_52_shape() {
  const v = new Variant();
  Assert.ok("setAsDOMString" in v);
  v.setAsDOMString("dom string");
  Assert.equal(variantValue(v), "dom string");

  v.setAsAString("a string");
  Assert.equal(variantValue(v), "a string");

  // A JS value becomes an XPConnect variant, which setFromVariant reads
  // through the 52 dataType getter.
  const copy = new Variant();
  copy.setFromVariant(42);
  Assert.equal(variantValue(copy), 42);
  copy.setFromVariant("from js");
  Assert.equal(variantValue(copy), "from js");

  Assert.ok(v instanceof Ci.nsIVariant153);
  Assert.ok(v instanceof Ci.nsIWritableVariant153);
});

add_task(function test_153_twin() {
  const v = Cc["@mozilla.org/variant;1"].createInstance(
    Ci.nsIWritableVariant153
  );
  Assert.ok(!("setAsDOMString" in v), "setAsDOMString is 52-only");
  Assert.ok(v.writable);
  v.setAsInt32(5);
  Assert.equal(variantValue(v), 5);
  v.setAsAUTF8String("utf8");
  Assert.equal(variantValue(v), "utf8");

  v.writable = false;
  Assert.throws(
    () => v.setAsInt32(6),
    e => e.result == Cr.NS_ERROR_OBJECT_IS_IMMUTABLE
  );
  Assert.ok(v instanceof Ci.nsIWritableVariant);
});
