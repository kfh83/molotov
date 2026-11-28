// nsIContentSecurityManager is declared as in Firefox 52, with
// isOriginPotentiallyTrustworthy; nsIContentSecurityManager153 has only
// performSecurityCheck and is served by the same object.

function run_test() {
  Assert.equal(
    Ci.nsIContentSecurityManager.number,
    "{3a9a1818-2ae8-4ec5-a340-8b29d31fca3b}"
  );
  Assert.notEqual(
    Ci.nsIContentSecurityManager153.number,
    Ci.nsIContentSecurityManager.number
  );

  const csm = Cc["@mozilla.org/contentsecuritymanager;1"].getService(
    Ci.nsIContentSecurityManager
  );
  Assert.ok("performSecurityCheck" in csm);
  Assert.ok("isOriginPotentiallyTrustworthy" in csm);

  const ssm = Services.scriptSecurityManager;
  const https = ssm.createContentPrincipal(
    Services.io.newURI("https://example.com/"),
    {}
  );
  const http = ssm.createContentPrincipal(
    Services.io.newURI("http://example.com/"),
    {}
  );
  Assert.ok(csm.isOriginPotentiallyTrustworthy(https));
  Assert.ok(!csm.isOriginPotentiallyTrustworthy(http));

  const csm153 = csm.QueryInterface(Ci.nsIContentSecurityManager153);
  Assert.ok("performSecurityCheck" in csm153);
}
