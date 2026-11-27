// nsISimpleEnumerator, nsIStringEnumerator and nsIUTF8StringEnumerator are
// declared as in Firefox 52, without the iterator base interfaces. The later
// declarations live on the 153-suffixed interfaces, which native enumerators
// also implement. XPConnect resolves Symbol.iterator on a wrapper typed as a
// 52 enumerator through its 153 twin, so for...of keeps working.

const SupportsInterfacePointer = Components.Constructor(
  "@mozilla.org/supports-interface-pointer;1",
  "nsISupportsInterfacePointer"
);
const SupportsString = Components.Constructor(
  "@mozilla.org/supports-string;1",
  "nsISupportsString"
);

const CATEGORY = "test-nsISimpleEnumerator-52";
const DIR_KEY = "TestNsISimpleEnumerator52List";

add_setup(function () {
  Services.catMan.addCategoryEntry(CATEGORY, "entry", "value", false, true);
  registerCleanupFunction(() =>
    Services.catMan.deleteCategoryEntry(CATEGORY, "entry", false)
  );
});

add_task(function test_iids() {
  Assert.equal(
    Ci.nsISimpleEnumerator.number,
    "{d1899240-f9d2-11d2-bdd6-000064657374}"
  );
  Assert.equal(
    Ci.nsIStringEnumerator.number,
    "{50d3ef6c-9380-4f06-9fb2-95488f7d141c}"
  );
  Assert.equal(
    Ci.nsIUTF8StringEnumerator.number,
    "{9bdf1010-3695-4907-95ed-83d0410ec307}"
  );
  for (const name of [
    "nsISimpleEnumerator",
    "nsIStringEnumerator",
    "nsIUTF8StringEnumerator",
  ]) {
    Assert.notEqual(Ci[name + "153"].number, Ci[name].number, name);
  }
});

// The category manager's enumerator implements both the simple and the
// string enumerators.
add_task(function test_category_enumerator_as_simple_enumerator() {
  const e = Services.catMan.enumerateCategories();
  Assert.ok("hasMoreElements" in e);
  Assert.ok("getNext" in e);
  Assert.ok(!("entries" in e), "entries is 153-only");

  const names = [];
  for (const category of e) {
    names.push(category.data);
  }
  Assert.ok(names.includes(CATEGORY), "for...of over a 52-typed enumerator");

  const e52 = Services.catMan.enumerateCategories();
  let found = false;
  while (e52.hasMoreElements()) {
    const category = e52.getNext().QueryInterface(Ci.nsISupportsCString);
    found ||= category.data == CATEGORY;
  }
  Assert.ok(found, "hasMoreElements/getNext");

  const e153 = Services.catMan
    .enumerateCategories()
    .QueryInterface(Ci.nsISimpleEnumerator153);
  Assert.ok(
    Array.from(e153.entries(Ci.nsISupportsCString), c => c.data).includes(
      CATEGORY
    ),
    "entries on the 153 twin"
  );
});

add_task(function test_category_enumerator_as_string_enumerators() {
  const utf8 = Services.catMan
    .enumerateCategories()
    .QueryInterface(Ci.nsIUTF8StringEnumerator);
  Assert.ok(!("entries" in utf8));
  // getNext resolves through the simple enumerator, which this wrapper met
  // first; hasMore belongs to the string enumerator alone.
  Assert.ok(utf8.hasMore(), "hasMore through the 52 UTF8 enumerator");

  const utf8153 = Services.catMan
    .enumerateCategories()
    .QueryInterface(Ci.nsIUTF8StringEnumerator153);
  Assert.ok([...utf8153].includes(CATEGORY), "iterates strings via 153");

  const str153 = Services.catMan
    .enumerateCategories()
    .QueryInterface(Ci.nsIStringEnumerator153);
  Assert.ok([...str153].includes(CATEGORY), "iterates AStrings via 153");

  const str = Services.catMan
    .enumerateCategories()
    .QueryInterface(Ci.nsIStringEnumerator);
  Assert.ok(str.hasMore());
});

// The INI parser returns an nsStringEnumerator, which implements the simple
// enumerator too, typed as the 52 nsIUTF8StringEnumerator.
add_task(function test_string_enumerator_returned_as_52() {
  const parser = Cc["@mozilla.org/xpcom/ini-parser-factory;1"]
    .getService(Ci.nsIINIParserFactory)
    .createINIParser(do_get_file("data/iniparser09.ini"));

  const sections = parser.getSections();
  Assert.ok("hasMore" in sections);
  Assert.ok(!("entries" in sections));
  Assert.deepEqual([...sections], ["section1"]);

  const keys = parser.getKeys("section1");
  const result = [];
  while (keys.hasMore()) {
    result.push(keys.getNext());
  }
  Assert.deepEqual(result, ["name1"]);

  const asString = parser
    .getSections()
    .QueryInterface(Ci.nsIStringEnumerator);
  Assert.deepEqual([...asString], ["section1"]);
});

// A JS iterator handed to native code becomes a native nsISimpleEnumerator.
add_task(function test_js_iterator_wrapped_natively() {
  const ip = new SupportsInterfacePointer();
  ip.data = [1, 2, 3].values();
  const e = ip.data.QueryInterface(Ci.nsISimpleEnumerator);
  Assert.ok(!("entries" in e));
  Assert.deepEqual([...e], [1, 2, 3]);

  ip.data = ["a", "b"].values();
  const e153 = ip.data.QueryInterface(Ci.nsISimpleEnumerator153);
  Assert.deepEqual([...e153], ["a", "b"]);
});

// JS-implemented 52 enumerators consumed by native code (the directory
// service unions the enumerators of every provider that aggregates).
add_task(function test_js_enumerators_consumed_natively() {
  // Cr only reflects failure codes; this is NS_SUCCESS_AGGREGATE_RESULT
  // (success, NS_ERROR_MODULE_FILES, code 2).
  const NS_SUCCESS_AGGREGATE_RESULT = 0x00520002;
  function makeProvider(values) {
    return {
      QueryInterface: ChromeUtils.generateQI([
        "nsIDirectoryServiceProvider",
        "nsIDirectoryServiceProvider2",
      ]),
      getFile() {
        throw Components.Exception("", Cr.NS_ERROR_FAILURE);
      },
      getFiles(prop) {
        if (prop != DIR_KEY) {
          return null;
        }
        Components.returnCode = NS_SUCCESS_AGGREGATE_RESULT;
        let index = 0;
        return {
          QueryInterface: ChromeUtils.generateQI(["nsISimpleEnumerator"]),
          hasMoreElements() {
            return index < values.length;
          },
          getNext() {
            if (index >= values.length) {
              throw Components.Exception("", Cr.NS_ERROR_FAILURE);
            }
            const s = new SupportsString();
            s.data = values[index++];
            return s;
          },
        };
      },
    };
  }

  const providers = [makeProvider(["a", "b"]), makeProvider(["c"])];
  for (const provider of providers) {
    Services.dirsvc
      .QueryInterface(Ci.nsIDirectoryService)
      .registerProvider(provider);
  }
  try {
    const union = Services.dirsvc.get(DIR_KEY, Ci.nsISimpleEnumerator);
    Assert.ok(!("entries" in union));
    const values = [];
    while (union.hasMoreElements()) {
      values.push(union.getNext().QueryInterface(Ci.nsISupportsString).data);
    }
    Assert.deepEqual(values.sort(), ["a", "b", "c"]);

    // The union only moves to its second enumerator from hasMoreElements,
    // which the JS iterator protocol never calls, so read just the first
    // element (from the last registered provider) through for...of support.
    const iterated = Services.dirsvc.get(DIR_KEY, Ci.nsISimpleEnumerator);
    const first = iterated[Symbol.iterator]().next();
    Assert.ok(!first.done);
    Assert.equal(first.value.QueryInterface(Ci.nsISupportsString).data, "c");
  } finally {
    for (const provider of providers) {
      Services.dirsvc
        .QueryInterface(Ci.nsIDirectoryService)
        .unregisterProvider(provider);
    }
  }
});
