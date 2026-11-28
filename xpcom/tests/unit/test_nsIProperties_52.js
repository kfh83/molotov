// nsIProperties is declared as in Firefox 52; the later getKeys returning an
// Array lives on nsIProperties153 as getKeys153, which the same objects
// implement.

function run_test() {
  Assert.equal(
    Ci.nsIProperties.number,
    "{78650582-4e93-4b60-8e85-26ebd3eb14ca}"
  );
  Assert.notEqual(Ci.nsIProperties153.number, Ci.nsIProperties.number);

  const props = Cu.createPersistentProperties().QueryInterface(
    Ci.nsIProperties
  );
  Assert.ok("getKeys" in props);
  Assert.ok(!("getKeys153" in props));
  Assert.ok(!props.has("missing"));
  Assert.throws(
    () => props.getKeys({}),
    e => e.result == Cr.NS_ERROR_NOT_IMPLEMENTED
  );

  const props153 = props.QueryInterface(Ci.nsIProperties153);
  Assert.throws(
    () => props153.getKeys153(),
    e => e.result == Cr.NS_ERROR_NOT_IMPLEMENTED
  );

  const dirsvc = Cc["@mozilla.org/file/directory_service;1"].getService(
    Ci.nsIProperties
  );
  // Services.dirsvc lists both twins, so the shared wrapper shows both.
  Assert.equal(typeof dirsvc.getKeys153, "function");
  Assert.throws(
    () => dirsvc.getKeys({}),
    e => e.result == Cr.NS_ERROR_NOT_IMPLEMENTED
  );
  const dirsvc153 = dirsvc.QueryInterface(Ci.nsIProperties153);
  Assert.ok(dirsvc153.has("TmpD"));
  Assert.ok(dirsvc153.get("TmpD", Ci.nsIFile).exists());
  Assert.throws(
    () => dirsvc153.getKeys153(),
    e => e.result == Cr.NS_ERROR_NOT_IMPLEMENTED
  );
}
