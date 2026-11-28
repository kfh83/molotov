"use strict";

// The 52 caps interfaces (nsIPrincipal, nsIScriptSecurityManager,
// nsIDomainPolicy/nsIDomainSet, nsIAddonPolicyService, nsIAddonContentPolicy)
// with their 52 IIDs, beside the 153 twins.

add_task(function test_iids() {
  Assert.equal(
    Ci.nsIPrincipal.number,
    "{3da7b133-f1a0-4de9-a2bc-5c49014c1077}"
  );
  Assert.ok(Ci.nsIPrincipal153);
  Assert.notEqual(Ci.nsIPrincipal153.number, Ci.nsIPrincipal.number);
  Assert.equal(
    Ci.nsIScriptSecurityManager.number,
    "{51daad87-3a0c-44cc-b620-7356801c9022}"
  );
  Assert.ok(Ci.nsIScriptSecurityManager153);
  Assert.equal(
    Ci.nsIDomainPolicy.number,
    "{82b24a20-6701-4d40-a0f9-f5dc7321b555}"
  );
  Assert.equal(Ci.nsIDomainSet.number, "{665c981b-0a0f-4229-ac06-a826e02d4f69}");
  Assert.equal(
    Ci.nsIAddonPolicyService.number,
    "{8a034ef9-9d14-4c5d-8319-06c1ab574baa}"
  );
  Assert.equal(
    Ci.nsIAddonContentPolicy.number,
    "{7a4fe60b-9131-45f5-83f3-dc63b5d71a5d}"
  );
  Assert.equal(Ci.nsIScriptSecurityManager.NO_APP_ID, 0);
  Assert.equal(Ci.nsIScriptSecurityManager.DEFAULT_PRIVATE_BROWSING_ID, undefined);
  Assert.equal(Ci.nsIScriptSecurityManager153.DEFAULT_PRIVATE_BROWSING_ID, 0);
});

add_task(function test_principal_52() {
  let ssm = Services.scriptSecurityManager;
  let uri = Services.io.newURI("http://example.com/");
  let p = ssm.getCodebasePrincipal(uri);
  Assert.ok(p instanceof Ci.nsIPrincipal);
  Assert.ok(p instanceof Ci.nsIPrincipal153);
  Assert.equal(p.origin, "http://example.com");
  Assert.ok(p.isCodebasePrincipal);
  Assert.equal(p.appStatus, Ci.nsIPrincipal.APP_STATUS_NOT_INSTALLED);
  Assert.equal(p.appId, Ci.nsIScriptSecurityManager.NO_APP_ID);
  Assert.equal(p.cspJSON, "{}");
  Assert.ok(p.equals(ssm.createCodebasePrincipalFromOrigin("http://example.com")));
  p.checkMayLoad(Services.io.newURI("http://example.com/a"), false, false);
  Assert.throws(
    () => p.checkMayLoad(Services.io.newURI("http://other.com/"), false, false),
    /NS_ERROR_DOM_BAD_URI/
  );
  p.QueryInterface(Ci.nsIPrincipal153);
  p.checkMayLoad153(Services.io.newURI("http://example.com/a"), false);
  Assert.ok(ssm.isSystemPrincipal(ssm.getSystemPrincipal()));
  Assert.ok(!ssm.isSystemPrincipal(p));
  Assert.ok(
    ssm.getAppCodebasePrincipal(uri, 0, false).equals(p) &&
      ssm.getNoAppCodebasePrincipal(uri).equals(p)
  );
  ssm.checkLoadURIWithPrincipal(p, Services.io.newURI("http://example.org/"), 0);
  ssm.checkSameOriginURI(uri, Services.io.newURI("http://example.com/b"), false);

  // 52 serialization through nsISerializationHelper round-trips.
  let helper = Cc["@mozilla.org/network/serialization-helper;1"].getService(
    Ci.nsISerializationHelper
  );
  let serialized = helper.serializeToString(p);
  let back = helper
    .deserializeObject(serialized)
    .QueryInterface(Ci.nsIPrincipal);
  Assert.ok(back.equals(p));
});

add_task(function test_domain_policy_52() {
  let policy = Services.scriptSecurityManager.activateDomainPolicy();
  try {
    Assert.ok(policy instanceof Ci.nsIDomainPolicy);
    let uri = Services.io.newURI("http://example.com/");
    policy.blacklist.add(uri);
    Assert.ok(policy.blacklist.contains(uri));
    Assert.ok(policy.blocklist.contains(uri));
    Assert.ok(!policy.whitelist.contains(uri));
  } finally {
    policy.deactivate();
  }
});

add_task(function test_addon_policies_52() {
  let aps = Cc["@mozilla.org/addons/policy-service;1"].getService(
    Ci.nsIAddonPolicyService
  );
  Assert.equal(typeof aps.baseCSP, "string");
  Assert.ok(aps.baseCSP.length);
  let cps = Cc["@mozilla.org/addons/content-policy;1"].getService(
    Ci.nsIAddonContentPolicy
  );
  Assert.equal(cps.validateAddonCSP("script-src 'self'; object-src 'self'"), null);
  Assert.equal(cps.CSP_ALLOW_ANY, undefined);
});
