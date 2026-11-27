// nsIWindowsRegKey is declared as in Firefox 52, with the native key attribute
// and the watching methods; nsIWindowsRegKey153 keeps the later declaration
// without them. The same objects implement both.

const CONTRACT = "@mozilla.org/windows-registry-key;1";
const TEST_PATH = "Software\\Mozilla\\test_nsIWindowsRegKey_52";

function run_test() {
  Assert.equal(
    Ci.nsIWindowsRegKey.number,
    "{2555b930-d64f-437e-9be7-0a2cb252c1f4}"
  );
  Assert.notEqual(Ci.nsIWindowsRegKey153.number, Ci.nsIWindowsRegKey.number);

  const key = Cc[CONTRACT].createInstance(Ci.nsIWindowsRegKey);
  for (const member of [
    "startWatching",
    "stopWatching",
    "isWatching",
    "hasChanged",
  ]) {
    Assert.ok(member in key, member);
  }
  // [noscript] in 52 as well.
  Assert.ok(!("key" in key));

  key.create(
    Ci.nsIWindowsRegKey.ROOT_KEY_CURRENT_USER,
    TEST_PATH,
    Ci.nsIWindowsRegKey.ACCESS_ALL
  );
  Assert.ok(!key.isWatching());
  key.startWatching(false);
  Assert.ok(key.isWatching());
  key.writeIntValue("value", 1);
  Assert.ok(key.hasChanged());
  Assert.ok(key.isWatching());
  key.stopWatching();
  Assert.ok(!key.isWatching());
  Assert.ok(!key.hasChanged());
  key.startWatching(true);
  key.close();
  Assert.ok(!key.isWatching());

  const key153 = Cc[CONTRACT].createInstance(Ci.nsIWindowsRegKey153);
  Assert.ok(!("startWatching" in key153));
  key153.open(
    Ci.nsIWindowsRegKey153.ROOT_KEY_CURRENT_USER,
    TEST_PATH,
    Ci.nsIWindowsRegKey153.ACCESS_ALL
  );
  Assert.equal(key153.readIntValue("value"), 1);
  Assert.ok(key153 instanceof Ci.nsIWindowsRegKey);
  key153.close();

  const parent = Cc[CONTRACT].createInstance(Ci.nsIWindowsRegKey153);
  parent.open(
    Ci.nsIWindowsRegKey153.ROOT_KEY_CURRENT_USER,
    "Software\\Mozilla",
    Ci.nsIWindowsRegKey153.ACCESS_ALL
  );
  parent.removeChild("test_nsIWindowsRegKey_52");
  parent.close();
}
