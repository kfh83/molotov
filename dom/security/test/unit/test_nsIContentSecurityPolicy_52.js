// nsIContentSecurityPolicy is declared as in Firefox 52; later members live on
// nsIContentSecurityPolicy153, which nsCSPContext also implements.

function run_test() {
  Assert.equal(
    Ci.nsIContentSecurityPolicy.number,
    "{b3c4c0ae-bd5e-4cad-87e0-8d210dbb3f9f}"
  );
  Assert.notEqual(
    Ci.nsIContentSecurityPolicy153.number,
    Ci.nsIContentSecurityPolicy.number
  );

  // 52 constants keep their 52 values; later-only constants stay on the twin.
  Assert.equal(Ci.nsIContentSecurityPolicy.REFERRER_DIRECTIVE, 15);
  Assert.equal(Ci.nsIContentSecurityPolicy.REQUIRE_SRI_FOR, 20);
  Assert.equal(Ci.nsIContentSecurityPolicy.VIOLATION_TYPE_EVAL, 2);
  Assert.equal(Ci.nsIContentSecurityPolicy153.VIOLATION_TYPE_EVAL, 1);
  Assert.equal(Ci.nsIContentSecurityPolicy.TRUSTED_TYPES_DIRECTIVE, undefined);
  Assert.equal(
    typeof Ci.nsIContentSecurityPolicy153.TRUSTED_TYPES_DIRECTIVE,
    "number"
  );

  const csp = Cc["@mozilla.org/cspcontext;1"].createInstance(
    Ci.nsIContentSecurityPolicy
  );
  for (const name of [
    "getReferrerPolicy",
    "requireSRIForType",
    "setRequestContext",
    "permits",
    "permitsAncestry",
    "shouldLoad",
    "getAllowsInline",
    "logViolationDetails",
  ]) {
    Assert.ok(name in csp, `52 member ${name}`);
  }

  const csp153 = csp.QueryInterface(Ci.nsIContentSecurityPolicy153);
  const selfURI = Services.io.newURI("https://example.com/");
  const principal = Services.scriptSecurityManager.createContentPrincipal(
    selfURI,
    {}
  );
  csp153.setRequestContextWithPrincipal(principal, selfURI, "", 0);
  csp153.appendPolicy("script-src 'self'", false, false);
  Assert.equal(csp.policyCount, 1);

  const D = Ci.nsIContentSecurityPolicy;
  const D153 = Ci.nsIContentSecurityPolicy153;
  const other = Services.io.newURI("https://other.example/x.js");
  const same = Services.io.newURI("https://example.com/x.js");

  // 52 permits(uri, directive, specific).
  Assert.ok(!csp.permits(other, D.SCRIPT_SRC_DIRECTIVE, false));
  Assert.ok(csp.permits(same, D.SCRIPT_SRC_DIRECTIVE, false));
  // Later permits through its renamed JS name.
  Assert.ok(
    !csp153.permits153(
      null,
      null,
      other,
      D153.SCRIPT_SRC_DIRECTIVE,
      false,
      false
    )
  );

  // Directives the later parser dropped report "not set".
  Assert.ok(!csp.getReferrerPolicy({}));
  Assert.ok(!csp.requireSRIForType(Ci.nsIContentPolicy.TYPE_SCRIPT));

  // 52 getAllowsInline(contentType, nonce, parserCreated, content, line).
  Assert.ok(
    !csp.getAllowsInline(Ci.nsIContentPolicy.TYPE_SCRIPT, "", false, "", 1)
  );
}
