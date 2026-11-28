/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

// Firefox 52's nsIContentPolicy (and its nsIContentPolicyBase parent) beside
// 153's nsIContentPolicy153: constants, the dispatcher service answering both,
// and 52-only policies consulted by 153 checks.

const CONTRACT = "@mozilla.org/layout/content-policy;1";
const registrar = Components.manager.QueryInterface(Ci.nsIComponentRegistrar);

function registerPolicy(name, policy) {
  const cid = Services.uuid.generateUUID();
  const contract = `@mozilla.org/tests/${name};1`;
  registrar.registerFactory(cid, name, contract, {
    createInstance(a, b) {
      return policy.QueryInterface(b || a);
    },
    QueryInterface: ChromeUtils.generateQI(["nsIFactory"]),
  });
  Services.catMan.addCategoryEntry(
    "content-policy",
    contract,
    contract,
    false,
    true
  );
  return () => {
    Services.catMan.deleteCategoryEntry("content-policy", contract, false);
    registrar.unregisterFactory(cid, registrar.getClassObject(cid, Ci.nsIFactory));
  };
}

function makeLoadInfo(spec) {
  const principal = Services.scriptSecurityManager.createContentPrincipal(
    Services.io.newURI("http://example.com/"),
    {}
  );
  const channel = NetUtil.newChannel({
    uri: spec,
    loadingPrincipal: principal,
    securityFlags:
      Ci.nsILoadInfo153.SEC_ALLOW_CROSS_ORIGIN_SEC_CONTEXT_IS_NULL,
    contentPolicyType: Ci.nsIContentPolicy.TYPE_OTHER,
  });
  return { principal, loadInfo: channel.loadInfo };
}

add_task(function test_constants() {
  Assert.equal(
    Ci.nsIContentPolicy.number,
    "{caad4f1f-d047-46ac-ae9d-dc598e4fb91b}"
  );
  Assert.equal(
    Ci.nsIContentPolicyBase.number,
    "{17418187-d86f-48dd-92d1-238838df0a4e}"
  );
  Assert.notEqual(Ci.nsIContentPolicy153.number, Ci.nsIContentPolicy.number);

  // 52-only constants.
  Assert.equal(Ci.nsIContentPolicy.TYPE_REFRESH, 8);
  Assert.equal(Ci.nsIContentPolicy.TYPE_XBL, 9);
  Assert.equal(Ci.nsIContentPolicy.TYPE_DATAREQUEST, 11);
  Assert.equal(Ci.nsIContentPolicy.TYPE_OBJECT_SUBREQUEST, 12);
  Assert.equal(Ci.nsIContentPolicy.TYPE_INTERNAL_XMLHTTPREQUEST, 33);
  Assert.equal(Ci.nsIContentPolicy.TYPE_INTERNAL_IMAGE_FAVICON, 41);
  // Shared constants keep their values.
  Assert.equal(Ci.nsIContentPolicy.TYPE_DOCUMENT, 6);
  Assert.equal(Ci.nsIContentPolicy153.TYPE_DOCUMENT, 6);
  Assert.equal(Ci.nsIContentPolicy.ACCEPT, 1);
  Assert.equal(Ci.nsIContentPolicy.REJECT_REQUEST, -1);
  // 153-only constants live on the 153 twin.
  Assert.equal(Ci.nsIContentPolicy.TYPE_SPECULATIVE, undefined);
  Assert.equal(Ci.nsIContentPolicy.REJECT_POLICY, undefined);
  Assert.equal(Ci.nsIContentPolicy153.TYPE_SPECULATIVE, 44);
  Assert.equal(Ci.nsIContentPolicy153.REJECT_POLICY, -5);
});

add_task(function test_service_wrappers() {
  const svc = Cc[CONTRACT].getService(Ci.nsIContentPolicy);
  Assert.equal(typeof svc.shouldLoad, "function");
  Assert.ok(!("shouldLoad153" in svc), "153 member absent on a 52 wrapper");
  Assert.ok(svc instanceof Ci.nsIContentPolicyBase);
  const svc153 = Cc[CONTRACT].getService(Ci.nsIContentPolicy153);
  Assert.equal(typeof svc153.shouldLoad153, "function");
});

add_task(function test_52_and_153_policies() {
  const seen52 = [];
  const policy52 = {
    shouldLoad(type, location, origin, context, mime, extra, principal) {
      seen52.push({ type, spec: location.spec, origin, principal });
      return location.spec.includes("blocked52")
        ? Ci.nsIContentPolicy.REJECT_REQUEST
        : Ci.nsIContentPolicy.ACCEPT;
    },
    shouldProcess() {
      return Ci.nsIContentPolicy.ACCEPT;
    },
    QueryInterface: ChromeUtils.generateQI(["nsIContentPolicy"]),
  };
  const seen153 = [];
  const policy153 = {
    shouldLoad153(location, loadInfo) {
      seen153.push(location.spec);
      return location.spec.includes("blocked153")
        ? Ci.nsIContentPolicy153.REJECT_POLICY
        : Ci.nsIContentPolicy153.ACCEPT;
    },
    shouldProcess153() {
      return Ci.nsIContentPolicy153.ACCEPT;
    },
    QueryInterface: ChromeUtils.generateQI(["nsIContentPolicy153"]),
  };
  const unregister52 = registerPolicy("policy52", policy52);
  const unregister153 = registerPolicy("policy153", policy153);
  try {
    const svc153 = Cc[CONTRACT].getService(Ci.nsIContentPolicy153);

    // A 153 check reaches the 52 policy with 52-shaped arguments.
    let { principal, loadInfo } = makeLoadInfo("http://example.org/ok");
    Assert.equal(
      svc153.shouldLoad153(Services.io.newURI("http://example.org/ok"), loadInfo),
      Ci.nsIContentPolicy.ACCEPT
    );
    let call = seen52.find(c => c.spec == "http://example.org/ok");
    Assert.ok(call, "52 policy consulted by a 153 check");
    Assert.equal(call.type, Ci.nsIContentPolicy.TYPE_OTHER);
    Assert.equal(call.origin.spec, "http://example.com/");
    Assert.ok(call.principal.equals(principal));
    Assert.ok(seen153.includes("http://example.org/ok"));

    ({ loadInfo } = makeLoadInfo("http://example.org/blocked52"));
    Assert.equal(
      svc153.shouldLoad153(
        Services.io.newURI("http://example.org/blocked52"),
        loadInfo
      ),
      Ci.nsIContentPolicy.REJECT_REQUEST
    );

    // A 52 call on the service reaches both policies.
    const svc = Cc[CONTRACT].getService(Ci.nsIContentPolicy);
    Assert.equal(
      svc.shouldLoad(
        Ci.nsIContentPolicy.TYPE_OTHER,
        Services.io.newURI("http://example.org/blocked153"),
        null,
        null,
        "",
        null,
        principal
      ),
      Ci.nsIContentPolicy153.REJECT_POLICY
    );
    Assert.ok(seen153.includes("http://example.org/blocked153"));
    Assert.equal(
      svc.shouldLoad(
        Ci.nsIContentPolicy.TYPE_IMAGE,
        Services.io.newURI("http://example.org/fine"),
        null,
        null,
        "",
        null,
        principal
      ),
      Ci.nsIContentPolicy.ACCEPT
    );
    call = seen52.find(c => c.spec == "http://example.org/fine");
    Assert.equal(call.type, Ci.nsIContentPolicy.TYPE_IMAGE);
  } finally {
    unregister52();
    unregister153();
  }
});
