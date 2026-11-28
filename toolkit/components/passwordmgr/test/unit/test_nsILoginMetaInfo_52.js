// nsILoginMetaInfo is declared as in Firefox 52; the breach alert time lives
// on nsILoginMetaInfo153, which derives from it.

function run_test() {
  Assert.equal(
    Ci.nsILoginMetaInfo.number,
    "{20d8eb40-c494-497f-b2a6-aaa32f807ebd}"
  );
  Assert.notEqual(Ci.nsILoginMetaInfo153.number, Ci.nsILoginMetaInfo.number);

  const login = Cc["@mozilla.org/login-manager/loginInfo;1"].createInstance(
    Ci.nsILoginInfo
  );
  // The 52 init has no optional parameters.
  login.init("https://example.com", "", null, "user", "pass", "", "");

  const meta = login.QueryInterface(Ci.nsILoginMetaInfo);
  meta.guid = "{d4e1a1f6-5ea0-40ee-bff5-da57982f21cf}";
  meta.timesUsed = 3;
  Assert.equal(meta.guid, "{d4e1a1f6-5ea0-40ee-bff5-da57982f21cf}");
  Assert.equal(meta.timesUsed, 3);

  Assert.ok(login instanceof Ci.nsILoginMetaInfo153);
  const meta153 = login.QueryInterface(Ci.nsILoginMetaInfo153);
  meta153.timeLastBreachAlertDismissed = 1500;
  Assert.equal(meta153.timeLastBreachAlertDismissed, 1500);
}
