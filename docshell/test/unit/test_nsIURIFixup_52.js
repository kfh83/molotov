// nsIURIFixup and nsIURIFixupInfo are declared as in Firefox 52. The later
// declarations live on as nsIURIFixup153 (getFixupURIInfo153, keywordToURI153,
// webNavigationFlagsToFixupFlags, forceHttpFixup, checkHost, isDomainKnown)
// and nsIURIFixupInfo153 (settable attributes, consumer153, keywordProviderId,
// postData, schemelessInput), implemented by the same URIFixup.sys.mjs objects.

"use strict";

add_setup(async () => {
  Services.prefs.setBoolPref("keyword.enabled", true);
  await setupSearchService();
  await addTestEngines();
  await SearchService.setDefault(
    SearchService.getEngineByName(kSearchEngineName),
    SearchService.CHANGE_REASON.UNKNOWN
  );
});

add_task(function test_iids_and_constants() {
  Assert.equal(
    Ci.nsIURIFixup.number,
    "{1da7e9d4-620b-4949-849a-1cd6077b1b2d}"
  );
  Assert.equal(
    Ci.nsIURIFixupInfo.number,
    "{4819f183-b532-4932-ac09-b309cd853be7}"
  );
  Assert.notEqual(Ci.nsIURIFixup153.number, Ci.nsIURIFixup.number);
  Assert.notEqual(Ci.nsIURIFixupInfo153.number, Ci.nsIURIFixupInfo.number);

  // 52 left bit 4 free; the private context flag is 153 only.
  Assert.equal(Ci.nsIURIFixup.FIXUP_FLAG_PRIVATE_CONTEXT, undefined);
  Assert.equal(Ci.nsIURIFixup153.FIXUP_FLAG_PRIVATE_CONTEXT, 4);
  Assert.equal(Ci.nsIURIFixup.FIXUP_FLAG_FIX_SCHEME_TYPOS, 8);
});

add_task(function test_service_implements_both() {
  let fixup = Cc["@mozilla.org/docshell/uri-fixup;1"].getService(
    Ci.nsIURIFixup
  );
  for (let name of [
    "createExposableURI",
    "createFixupURI",
    "getFixupURIInfo",
    "keywordToURI",
    "isDomainWhitelisted",
  ]) {
    Assert.equal(typeof fixup[name], "function", name);
  }
  // The JS service has no class info: script sees 153 members after a QI.
  Assert.equal(fixup.QueryInterface(Ci.nsIURIFixup153), fixup);
  for (let name of [
    "getFixupURIInfo153",
    "keywordToURI153",
    "webNavigationFlagsToFixupFlags",
  ]) {
    Assert.equal(typeof fixup[name], "function", name);
  }
});

add_task(function test_createFixupURI() {
  let uri = Services.uriFixup.createFixupURI(
    "example.com",
    Ci.nsIURIFixup.FIXUP_FLAG_NONE
  );
  Assert.equal(uri.spec, "http://example.com/");

  let postData = {};
  uri = Services.uriFixup.createFixupURI(
    "https://example.org/a",
    Ci.nsIURIFixup.FIXUP_FLAG_NONE,
    postData
  );
  Assert.equal(uri.spec, "https://example.org/a");
  Assert.equal(postData.value, null);

  Assert.throws(
    () => Services.uriFixup.createFixupURI("", 0),
    /NS_ERROR_ILLEGAL_VALUE/
  );
});

add_task(async function test_keyword_with_post_data() {
  let postEngine = SearchService.getEngineByName(kPostSearchEngineName);
  await SearchService.setDefault(
    postEngine,
    SearchService.CHANGE_REASON.UNKNOWN
  );

  let postData = {};
  let info = Services.uriFixup.getFixupURIInfo(
    "foo bar",
    Ci.nsIURIFixup.FIXUP_FLAG_ALLOW_KEYWORD_LOOKUP,
    postData
  );
  Assert.ok(info.QueryInterface(Ci.nsIURIFixupInfo));
  Assert.equal(info.preferredURI.spec, kPostSearchEngineURL);

  postData = {};
  info = Services.uriFixup.keywordToURI("foo bar", postData);
  Assert.ok(postData.value, "52 keywordToURI hands out the POST data");
  let sent = NetUtil.readInputStreamToString(
    postData.value,
    postData.value.available()
  );
  Assert.ok(sent.includes("q=foo"), sent);
  Assert.equal(info.keywordAsSent, "foo bar");
  Assert.equal(info.keywordProviderName, kPostSearchEngineName);
  // keywordProviderId is 153 only; the JS info object has no class info.
  Assert.equal(
    info.QueryInterface(Ci.nsIURIFixupInfo153).keywordProviderId,
    postEngine.id
  );

  await SearchService.setDefault(
    SearchService.getEngineByName(kSearchEngineName),
    SearchService.CHANGE_REASON.UNKNOWN
  );
});

add_task(function test_keywordToURI() {
  let info = Services.uriFixup.keywordToURI("?  hello ");
  Assert.equal(
    info.preferredURI.spec,
    kSearchEngineURL.replace("{searchTerms}", "hello")
  );
  Assert.equal(info.keywordAsSent, "hello");
  Assert.equal(info.keywordProviderName, kSearchEngineName);

  let info153 = Services.uriFixup.keywordToURI153("hello", false);
  Assert.equal(info153.preferredURI.spec, info.preferredURI.spec);
  Assert.equal(
    info153.keywordProviderId,
    SearchService.getEngineByName(kSearchEngineName).id
  );
});

add_task(function test_getFixupURIInfo153() {
  let info = Services.uriFixup.getFixupURIInfo153("example.com");
  Assert.ok(info.QueryInterface(Ci.nsIURIFixupInfo153));
  Assert.equal(info.preferredURI.spec, "http://example.com/");
  Assert.equal(info.postData, null);
  Assert.equal(
    info.schemelessInput,
    Ci.nsILoadInfo153.SchemelessInputTypeSchemeless
  );

  // Native 153 callers reach getFixupURIInfo153 through nsIURIFixup153.
  Services.scriptSecurityManager.checkLoadURIStrWithPrincipal(
    Services.scriptSecurityManager.getSystemPrincipal(),
    "http://example.org/",
    0
  );
});

add_task(function test_createExposableURI() {
  let uri = Services.io.newURI("http://user:pass@example.com/path");
  Assert.equal(
    Services.uriFixup.createExposableURI(uri).spec,
    "http://example.com/path"
  );

  let plain = Services.io.newURI("http://example.com/");
  Assert.equal(Services.uriFixup.createExposableURI(plain), plain);

  Services.prefs.setBoolPref("browser.fixup.hide_user_pass", false);
  Assert.equal(Services.uriFixup.createExposableURI(uri).spec, uri.spec);
  Services.prefs.clearUserPref("browser.fixup.hide_user_pass");

  let wyciwyg = Services.io.newURI("wyciwyg://123/http://example.com/bar");
  Assert.equal(
    Services.uriFixup.createExposableURI(wyciwyg).spec,
    "http://example.com/bar"
  );
});

add_task(function test_isDomainWhitelisted() {
  Services.prefs.setBoolPref("browser.fixup.domainwhitelist.nonsense", true);
  Assert.ok(Services.uriFixup.isDomainWhitelisted("nonsense", 4294967295));
  // A trailing dot is dropped before looking up the pref.
  Assert.ok(Services.uriFixup.isDomainWhitelisted("nonsense.", 8));
  Assert.ok(!Services.uriFixup.isDomainWhitelisted("other", 4294967295));
  Services.prefs.clearUserPref("browser.fixup.domainwhitelist.nonsense");
});

add_task(function test_consumer() {
  let windowlessBrowser = Services.appShell.createWindowlessBrowser(false);
  let docShell = windowlessBrowser.docShell;
  let browsingContext = docShell.browsingContext;

  // The JS info objects have no class info: script sees the members of the
  // interfaces it QI'd to.
  // 153 sets the BrowsingContext; 52 readers get its docshell.
  let info = Services.uriFixup.getFixupURIInfo153("example.com");
  info.QueryInterface(Ci.nsIURIFixupInfo);
  Assert.strictEqual(info.consumer, null);
  info.consumer153 = browsingContext;
  Assert.equal(info.consumer153, browsingContext);
  Assert.equal(info.consumer, docShell);

  // 52 sets the docshell; 153 readers get its BrowsingContext.
  info = Services.uriFixup.getFixupURIInfo("example.com", 0);
  info.QueryInterface(Ci.nsIURIFixupInfo153);
  info.consumer = docShell;
  Assert.equal(info.consumer, docShell);
  Assert.equal(info.consumer153, browsingContext);

  windowlessBrowser.close();
});
