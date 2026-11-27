// nsICategoryManager is declared as in Firefox 52, with string arguments; the
// later ACString members live on nsICategoryManager153 as <name>153, which the
// same object implements.

function freshHas(member) {
  const sb = Cu.Sandbox(Services.scriptSecurityManager.getSystemPrincipal(), {
    freshCompartment: true,
  });
  return Cu.evalInSandbox(
    `"${member}" in Components.classes["@mozilla.org/categorymanager;1"]
       .getService(Components.interfaces.nsICategoryManager)`,
    sb
  );
}

function collect(enumerator, iface, map) {
  const result = [];
  while (enumerator.hasMoreElements()) {
    result.push(map(enumerator.getNext().QueryInterface(iface)));
  }
  return result;
}

function run_test() {
  Assert.equal(
    Ci.nsICategoryManager.number,
    "{3275b2cd-af6d-429a-80d7-f0c5120342ac}"
  );
  Assert.notEqual(
    Ci.nsICategoryManager153.number,
    Ci.nsICategoryManager.number
  );

  for (const member of [
    "getCategoryEntry",
    "addCategoryEntry",
    "deleteCategoryEntry",
    "deleteCategory",
    "enumerateCategory",
    "enumerateCategories",
  ]) {
    Assert.ok(freshHas(member), member);
    Assert.ok(!freshHas(member + "153"), member + "153");
  }

  const cat = "test-nsICategoryManager-52";
  const catMan = Cc["@mozilla.org/categorymanager;1"].getService(
    Ci.nsICategoryManager
  );
  Assert.equal(catMan.addCategoryEntry(cat, "a", "one", false, true), null);
  Assert.equal(catMan.getCategoryEntry(cat, "a"), "one");
  Assert.equal(catMan.addCategoryEntry(cat, "a", "two", false, true), "one");
  Assert.throws(
    () => catMan.getCategoryEntry(cat, "missing"),
    e => e.result == Cr.NS_ERROR_NOT_AVAILABLE
  );
  Assert.throws(
    () => catMan.addCategoryEntry(cat, "b", "x", false),
    /Not enough arguments/
  );
  Assert.deepEqual(
    collect(
      catMan.enumerateCategory(cat),
      Ci.nsISupportsCString,
      e => e.data
    ),
    ["a"]
  );

  const catMan153 = catMan.QueryInterface(Ci.nsICategoryManager153);
  Assert.equal(catMan153.getCategoryEntry153(cat, "a"), "two");
  catMan153.addCategoryEntry153(cat, "b", "three", false, true);
  Assert.deepEqual(
    collect(
      catMan153.enumerateCategory153(cat),
      Ci.nsICategoryEntry,
      e => e.entry
    ),
    ["a", "b"]
  );
  catMan153.deleteCategoryEntry153(cat, "b", false);
  Assert.throws(
    () => catMan.getCategoryEntry(cat, "b"),
    e => e.result == Cr.NS_ERROR_NOT_AVAILABLE
  );

  catMan.deleteCategoryEntry(cat, "a", false);
  Assert.throws(
    () => catMan153.getCategoryEntry153(cat, "a"),
    e => e.result == Cr.NS_ERROR_NOT_AVAILABLE
  );
  catMan.deleteCategory(cat);
}
