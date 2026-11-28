// nsILoadInfo and nsILoadContextInfo are declared as in Firefox 52. Later
// members live on nsILoadInfo153, a twin deriving from nsILoadInfo, and on
// nsILoadContextInfo153; the same objects implement both.

"use strict";

const IIDS_52 = {
  nsILoadInfo: "{ddc65bf9-2f60-41ab-b22a-4f1ae9efcd36}",
  nsILoadContextInfo: "{555e2f8a-a1f6-41dd-88ca-ed4ed6b98a22}",
};

const MEMBERS_52 = [
  "loadingPrincipal",
  "triggeringPrincipal",
  "principalToInherit",
  "loadingDocument",
  "securityFlags",
  "securityMode",
  "isInThirdPartyContext",
  "cookiePolicy",
  "forceInheritPrincipal",
  "forceInheritPrincipalOverruleOwner",
  "loadingSandboxed",
  "aboutBlankInherits",
  "allowChrome",
  "disallowScript",
  "dontFollowRedirects",
  "loadErrorPage",
  "externalContentPolicyType",
  "upgradeInsecureRequests",
  "verifySignedContent",
  "enforceSRI",
  "forceInheritPrincipalDropped",
  "innerWindowID",
  "outerWindowID",
  "parentOuterWindowID",
  "frameOuterWindowID",
  "resetPrincipalsToNullPrincipal",
  "originAttributes",
  "enforceSecurity",
  "initialSecurityCheckDone",
  "appendRedirectedPrincipal",
  "redirectChainIncludingInternalRedirects",
  "redirectChain",
  "forcePreflight",
  "isPreflight",
  "tainting",
  "maybeIncreaseTainting",
  "isTopLevelLoad",
];

function newChannel(spec) {
  return NetUtil.newChannel({
    uri: spec,
    loadUsingSystemPrincipal: true,
    securityFlags: Ci.nsILoadInfo.SEC_ALLOW_CROSS_ORIGIN_DATA_IS_NULL,
    contentPolicyType: Ci.nsIContentPolicy.TYPE_OTHER,
  });
}

add_task(function test_iids_and_constants() {
  for (const [name, iid] of Object.entries(IIDS_52)) {
    Assert.equal(Ci[name].number, iid, name);
    Assert.notEqual(Ci[name + "153"].number, iid, name + "153");
  }

  const LI = Ci.nsILoadInfo;
  Assert.equal(LI.SEC_NORMAL, 0);
  Assert.equal(LI.SEC_REQUIRE_SAME_ORIGIN_DATA_INHERITS, 1 << 0);
  Assert.equal(LI.SEC_REQUIRE_SAME_ORIGIN_DATA_IS_BLOCKED, 1 << 1);
  Assert.equal(LI.SEC_ALLOW_CROSS_ORIGIN_DATA_INHERITS, 1 << 2);
  Assert.equal(LI.SEC_ALLOW_CROSS_ORIGIN_DATA_IS_NULL, 1 << 3);
  Assert.equal(LI.SEC_REQUIRE_CORS_DATA_INHERITS, 1 << 4);
  Assert.equal(LI.SEC_COOKIES_INCLUDE, 1 << 5);
  Assert.equal(LI.SEC_COOKIES_SAME_ORIGIN, 2 << 5);
  Assert.equal(LI.SEC_FORCE_INHERIT_PRINCIPAL_OVERRULE_OWNER, 1 << 14);
  Assert.equal(LI.TAINTING_BASIC, 0);
  Assert.equal(LI.TAINTING_CORS, 1);
  Assert.equal(LI.TAINTING_OPAQUE, 2);

  // 153 names of the same bits, and 153-only constants, live on the twin.
  for (const name of [
    "SEC_REQUIRE_SAME_ORIGIN_INHERITS_SEC_CONTEXT",
    "SEC_ALLOW_CROSS_ORIGIN_SEC_CONTEXT_IS_NULL",
    "SEC_REQUIRE_CORS_INHERITS_SEC_CONTEXT",
    "HTTPS_ONLY_EXEMPT",
    "BLOCKING_REASON_NONE",
  ]) {
    Assert.equal(LI[name], undefined, name);
    Assert.equal(typeof Ci.nsILoadInfo153[name], "number", name);
  }
  Assert.equal(
    Ci.nsILoadInfo153.SEC_ALLOW_CROSS_ORIGIN_SEC_CONTEXT_IS_NULL,
    LI.SEC_ALLOW_CROSS_ORIGIN_DATA_IS_NULL
  );
  // The derived twin also carries the 52 constants.
  Assert.equal(
    Ci.nsILoadInfo153.SEC_ALLOW_CROSS_ORIGIN_DATA_IS_NULL,
    LI.SEC_ALLOW_CROSS_ORIGIN_DATA_IS_NULL
  );
});

add_task(function test_load_info_52() {
  const loadInfo = newChannel("data:text/plain,loadinfo").loadInfo;
  Assert.ok(loadInfo instanceof Ci.nsILoadInfo);
  for (const name of MEMBERS_52) {
    Assert.ok(name in loadInfo, name);
  }

  Assert.ok(loadInfo.loadingPrincipal.isSystemPrincipal);
  Assert.ok(loadInfo.triggeringPrincipal.isSystemPrincipal);
  Assert.equal(loadInfo.loadingDocument, null);
  Assert.equal(
    loadInfo.securityFlags,
    Ci.nsILoadInfo.SEC_ALLOW_CROSS_ORIGIN_DATA_IS_NULL
  );
  Assert.equal(
    loadInfo.securityMode,
    Ci.nsILoadInfo.SEC_ALLOW_CROSS_ORIGIN_DATA_IS_NULL
  );
  // 52: SEC_COOKIES_DEFAULT resolves to INCLUDE unless the load is CORS.
  Assert.equal(loadInfo.cookiePolicy, Ci.nsILoadInfo.SEC_COOKIES_INCLUDE);
  Assert.equal(
    loadInfo.externalContentPolicyType,
    Ci.nsIContentPolicy.TYPE_OTHER
  );
  for (const name of [
    "forceInheritPrincipal",
    "forceInheritPrincipalOverruleOwner",
    "loadingSandboxed",
    "aboutBlankInherits",
    "allowChrome",
    "disallowScript",
    "dontFollowRedirects",
    "loadErrorPage",
    "upgradeInsecureRequests",
    "verifySignedContent",
    "enforceSRI",
    "forceInheritPrincipalDropped",
    "forcePreflight",
    "isPreflight",
    "isInThirdPartyContext",
  ]) {
    Assert.strictEqual(loadInfo[name], false, name);
  }
  Assert.equal(loadInfo.innerWindowID, 0);
  Assert.equal(loadInfo.outerWindowID, 0);
  Assert.equal(loadInfo.parentOuterWindowID, 0);
  Assert.equal(loadInfo.frameOuterWindowID, 0);
  Assert.ok(loadInfo.isTopLevelLoad);
  Assert.equal(loadInfo.originAttributes.userContextId, 0);

  loadInfo.enforceSRI = true;
  Assert.ok(loadInfo.enforceSRI);

  Assert.equal(loadInfo.tainting, Ci.nsILoadInfo.TAINTING_BASIC);
  loadInfo.maybeIncreaseTainting(Ci.nsILoadInfo.TAINTING_CORS);
  Assert.equal(loadInfo.tainting, Ci.nsILoadInfo.TAINTING_CORS);

  Assert.equal(loadInfo.redirectChain.length, 0);
  Assert.equal(loadInfo.redirectChainIncludingInternalRedirects.length, 0);
  const principal = Services.scriptSecurityManager.getSystemPrincipal();
  loadInfo.appendRedirectedPrincipal(principal, false);
  loadInfo.appendRedirectedPrincipal(principal, true);
  Assert.equal(loadInfo.redirectChain.length, 1);
  Assert.equal(loadInfo.redirectChainIncludingInternalRedirects.length, 2);
});

add_task(function test_load_info_153() {
  const loadInfo = newChannel("data:text/plain,loadinfo153").loadInfo;
  Assert.ok(loadInfo instanceof Ci.nsILoadInfo153);
  const loadInfo153 = loadInfo.QueryInterface(Ci.nsILoadInfo153);
  Assert.equal(loadInfo153, loadInfo);
  Assert.equal(loadInfo153.loadingDocument153, null);
  Assert.equal(loadInfo153.browsingContextID, 0);
  Assert.equal(typeof loadInfo153.httpsOnlyStatus, "number");
  // NetUtil.newChannel marks system principal loads.
  Assert.ok(loadInfo153.allowDeprecatedSystemRequests);
  loadInfo153.setIsInThirdPartyContext153(true);
  Assert.ok(loadInfo.isInThirdPartyContext);
  // The 52 members stay reachable through the derived twin.
  Assert.ok(loadInfo153.loadingPrincipal.isSystemPrincipal);
  Assert.equal(loadInfo153.cookiePolicy, Ci.nsILoadInfo.SEC_COOKIES_INCLUDE);
  // The twin's principal members, typed with the 153 principal.
  Assert.equal(loadInfo153.loadingPrincipal153, loadInfo.loadingPrincipal);
  Assert.equal(loadInfo153.triggeringPrincipal153, loadInfo.triggeringPrincipal);
  Assert.equal(loadInfo153.principalToInherit153, loadInfo.principalToInherit);
});

add_task(function test_reset_principals_to_null_principal() {
  const loadInfo = newChannel("data:text/plain,reset").loadInfo;
  loadInfo.resetPrincipalsToNullPrincipal();
  Assert.ok(loadInfo.triggeringPrincipal.isNullPrincipal);
  Assert.ok(loadInfo.loadingPrincipal.isNullPrincipal);
  Assert.ok(loadInfo.principalToInherit.isNullPrincipal);
  Assert.ok(
    loadInfo.securityFlags &
      Ci.nsILoadInfo.SEC_FORCE_INHERIT_PRINCIPAL_OVERRULE_OWNER
  );
});

add_task(async function test_security_check_through_asyncOpen2() {
  const chan = newChannel("data:text/plain,checked");
  const loadInfo = chan.loadInfo;
  Assert.ok(!loadInfo.initialSecurityCheckDone);
  await new Promise((resolve, reject) => {
    chan.asyncOpen2({
      QueryInterface: ChromeUtils.generateQI([
        "nsIStreamListener",
        "nsIRequestObserver",
      ]),
      onStartRequest() {},
      onDataAvailable(request, context, stream, offset, count) {
        NetUtil.readInputStreamToString(stream, count);
      },
      onStopRequest(request, context, status) {
        if (!Components.isSuccessCode(status)) {
          reject(new Components.Exception("load failed", status));
          return;
        }
        resolve();
      },
    });
  });
  Assert.ok(loadInfo.initialSecurityCheckDone);
  Assert.ok(loadInfo.enforceSecurity);
});

add_task(function test_load_context_info() {
  const factory = Services.loadContextInfo;
  const info = factory.private;
  Assert.ok(info instanceof Ci.nsILoadContextInfo);
  Assert.ok(info.isPrivate);
  Assert.ok(!info.isAnonymous);
  Assert.equal(info.originAttributes.privateBrowsingId, 1);
  const info153 = info.QueryInterface(Ci.nsILoadContextInfo153);
  Assert.ok(info153.isPrivate);
  Assert.ok(factory.custom(true, {}).isAnonymous);
  Assert.ok(!factory.default.isPrivate);
});
