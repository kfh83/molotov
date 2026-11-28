// nsIPrefBranch, nsIPrefService and nsIPrefLocalizedString are declared as in
// Firefox 52; the later declarations are their ...153 twins. Pref branches and
// the pref service list both twins in their class info, the 153 twins first,
// so 153's optional-default getters and two-argument addObserver keep working
// beside the 52 members.

function run_test() {
  Assert.equal(
    Ci.nsIPrefBranch.number,
    "{55d25e49-793f-4727-a69f-de8b15f4b985}"
  );
  Assert.equal(
    Ci.nsIPrefService.number,
    "{1f84fd56-3956-40df-b86a-1ea01402ee96}"
  );
  Assert.equal(
    Ci.nsIPrefLocalizedString.number,
    "{ae419e24-1dd1-11b2-b39a-d3e5e7073802}"
  );
  for (const name of [
    "nsIPrefBranch",
    "nsIPrefService",
    "nsIPrefLocalizedString",
  ]) {
    Assert.notEqual(Ci[name + "153"].number, Ci[name].number);
  }
  Assert.equal(Ci.nsIPrefBranch.PREF_STRING, 32);
  Assert.equal(Ci.nsIPrefBranch153.PREF_STRING, 32);

  const ifaces = Services.prefs
    .QueryInterface(Ci.nsIClassInfo153)
    .interfaces.map(iid => iid.number);
  Assert.deepEqual(ifaces, [
    Ci.nsIPrefBranch153.number,
    Ci.nsIPrefService153.number,
    Ci.nsIPrefBranch.number,
    Ci.nsIPrefBranch2.number,
    Ci.nsIPrefBranchInternal.number,
    Ci.nsIPrefService.number,
  ]);

  Assert.ok(Services.prefs instanceof Ci.nsIPrefService);
  Assert.ok(Services.prefs instanceof Ci.nsIPrefService153);
  Assert.ok(Services.prefs instanceof Ci.nsIPrefBranch);
  Assert.ok(Services.prefs instanceof Ci.nsIPrefBranch153);
  Assert.equal(
    Ci.nsIPrefBranch2.number,
    "{8892016d-07f7-4530-b5c1-d73dfcde4a1c}"
  );
  Assert.equal(
    Ci.nsIPrefBranchInternal.number,
    "{355bd1e9-248a-438b-809d-e0db1b287882}"
  );
  Assert.ok(Services.prefs instanceof Ci.nsIPrefBranch2);
  Assert.ok(Services.prefs instanceof Ci.nsIPrefBranchInternal);
  const branch2 = Services.prefs
    .getBranch("test52.")
    .QueryInterface(Ci.nsIPrefBranch2);
  Assert.ok(branch2 instanceof Ci.nsIPrefBranchInternal);
  Assert.equal(branch2.root, "test52.");
  Assert.equal(typeof Services.prefs.readUserPrefs, "function");
  Assert.equal(typeof Services.prefs.resetUserPrefs, "function");

  // 52-shaped calls on a branch.
  const branch = Services.prefs.getBranch("test52.");
  Assert.ok(branch instanceof Ci.nsIPrefBranch153);
  Assert.equal(branch.root, "test52.");
  branch.setCharPref("char", "value");
  Assert.equal(branch.getCharPref("char"), "value");
  Assert.equal(branch.getPrefType("char"), Ci.nsIPrefBranch.PREF_STRING);
  branch.setIntPref("int", 5);
  branch.setBoolPref("bool", true);

  const count = {};
  const children = branch.getChildList("", count);
  Assert.equal(count.value, 3);
  Assert.deepEqual(children.sort(), ["bool", "char", "int"]);
  Assert.deepEqual(branch.getChildList("").sort(), ["bool", "char", "int"]);
  Assert.deepEqual(branch.getChildList153("").sort(), ["bool", "char", "int"]);

  Assert.throws(() => branch.resetBranch(""), /NS_ERROR_NOT_IMPLEMENTED/);

  // The 153 forms stay reachable on the same object.
  Assert.equal(branch.getBoolPref("missing", true), true);
  Assert.equal(branch.getIntPref("missing", 7), 7);
  branch.setStringPref("utf8", "\u00e9t\u00e9");
  Assert.equal(branch.getStringPref("utf8"), "\u00e9t\u00e9");

  const seen = [];
  const observer = {
    observe(subject, topic, data) {
      Assert.ok(subject instanceof Ci.nsIPrefBranch);
      seen.push(data);
    },
  };
  branch.addObserver("int", observer, false);
  branch.setIntPref("int", 6);
  branch.removeObserver("int", observer);
  branch.addObserver("int", observer);
  branch.setIntPref("int", 7);
  branch.removeObserver("int", observer);
  branch.setIntPref("int", 8);
  Assert.deepEqual(seen, ["int", "int"]);

  const defaults = Services.prefs
    .QueryInterface(Ci.nsIPrefService)
    .getDefaultBranch("test52.");
  Assert.ok(defaults instanceof Ci.nsIPrefBranch);
  Assert.equal(defaults.root, "test52.");

  // nsIPrefLocalizedString, 52 members.
  const str = Cc["@mozilla.org/pref-localizedstring;1"].createInstance(
    Ci.nsIPrefLocalizedString
  );
  // The size counts the characters passed; a longer string throws (in 52
  // too).
  Assert.throws(
    () => str.setDataWithLength(3, "abcdef"),
    /NS_ERROR_XPC_NOT_ENOUGH_CHARS_IN_STRING/
  );
  str.setDataWithLength(3, "abc");
  Assert.equal(str.data, "abc");
  Assert.equal(str.toString(), "abc");
  Assert.ok(str instanceof Ci.nsIPrefLocalizedString153);
  Assert.ok(str instanceof Ci.nsISupportsString);
  branch.setComplexValue("localized", Ci.nsIPrefLocalizedString, str);
  Assert.equal(
    branch.getComplexValue("localized", Ci.nsIPrefLocalizedString).data,
    "abc"
  );
  Assert.equal(
    branch.getComplexValue("localized", Ci.nsIPrefLocalizedString153).data,
    "abc"
  );

  // 52 reads and writes Unicode prefs through nsISupportsString.
  const wide = Cc["@mozilla.org/supports-string;1"].createInstance(
    Ci.nsISupportsString
  );
  wide.data = "\u65e5\u672c";
  branch.setComplexValue("wide", Ci.nsISupportsString, wide);
  Assert.equal(
    branch.getComplexValue("wide", Ci.nsISupportsString).data,
    "\u65e5\u672c"
  );
  Assert.equal(branch.getStringPref("wide"), "\u65e5\u672c");

  // nsIPrefService.readUserPrefs with a file.
  const file = do_get_tempdir();
  file.append("prefs52.js");
  const stream = Cc["@mozilla.org/network/file-output-stream;1"].createInstance(
    Ci.nsIFileOutputStream
  );
  stream.init(file, -1, -1, 0);
  const text = 'user_pref("test52.read", 42);\n';
  stream.write(text, text.length);
  stream.close();
  Services.prefs.readUserPrefs(file);
  Assert.equal(branch.getIntPref("read"), 42);

  // A wrapper first reached through the 52 nsIPrefService in a fresh
  // compartment resolves both twins' members.
  const sb = Cu.Sandbox(Services.scriptSecurityManager.getSystemPrincipal(), {
    freshCompartment: true,
  });
  Assert.ok(
    Cu.evalInSandbox(
      `const prefs = Components.classes["@mozilla.org/preferences-service;1"]
         .getService(Components.interfaces.nsIPrefService);
       const b = prefs.getBranch("test52.");
       const c = {};
       const list = b.getChildList("", c);
       list.length == c.value &&
         b.getBoolPref("missing", true) &&
         b.getStringPref("utf8") == "\u00e9t\u00e9" &&
         typeof prefs.readUserPrefsFromFile == "function";`,
      sb,
      undefined,
      "resource://gre/modules/test_nsIPrefBranch_52.js"
    )
  );

  Services.prefs.deleteBranch("test52.");
}
