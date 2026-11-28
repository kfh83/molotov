// nsIEffectiveTLDService is declared as in Firefox 52 (no site, schemeless
// site, known public suffix or root domain members); nsIEffectiveTLDService153
// keeps the later declaration. The members both share keep one name.

"use strict";

add_task(function test_nsIEffectiveTLDService_52() {
  Assert.equal(
    Ci.nsIEffectiveTLDService.number,
    "{68067eb5-ad8d-43cb-a043-1cc85ebe06e7}"
  );
  Assert.notEqual(
    Ci.nsIEffectiveTLDService153.number,
    Ci.nsIEffectiveTLDService.number
  );

  const present52 = [
    "getPublicSuffix",
    "getBaseDomain",
    "getPublicSuffixFromHost",
    "getBaseDomainFromHost",
    "getNextSubDomain",
  ];
  const absent = [
    "getKnownPublicSuffix",
    "getSchemelessSite",
    "getSchemelessSiteFromHost",
    "getSite",
    "getKnownPublicSuffixFromHost",
    "hasRootDomain",
    "hasKnownPublicSuffix",
    "hasKnownPublicSuffixFromHost",
  ];
  const sb = Cu.Sandbox(Services.scriptSecurityManager.getSystemPrincipal(), {
    freshCompartment: true,
  });
  sb.names = present52.concat(absent);
  const has = Cu.evalInSandbox(
    `const etld = Components.classes[
         "@mozilla.org/network/effective-tld-service;1"
       ].getService(Components.interfaces.nsIEffectiveTLDService);
     const r = names.map(n => n in etld);
     r.push(etld.getBaseDomainFromHost("www.bbc.co.uk"));
     r;`,
    sb,
    undefined,
    "resource://gre/modules/test_nsIEffectiveTLDService_52.js"
  );
  Assert.deepEqual(
    has,
    present52
      .map(() => true)
      .concat(absent.map(() => false))
      .concat(["bbc.co.uk"])
  );

  const etld = Cc["@mozilla.org/network/effective-tld-service;1"].getService(
    Ci.nsIEffectiveTLDService
  );
  Assert.equal(etld.getPublicSuffixFromHost("www.bbc.co.uk"), "co.uk");
  Assert.equal(etld.getNextSubDomain("player.bbc.co.uk"), "bbc.co.uk");
  const uri = Services.io.newURI("https://www.developer.mozilla.org/");
  Assert.equal(etld.getBaseDomain(uri, 1), "developer.mozilla.org");

  const etld153 = etld.QueryInterface(Ci.nsIEffectiveTLDService153);
  Assert.equal(etld153.getSite(uri), "https://mozilla.org");
  Assert.ok(etld153.hasRootDomain("www.mozilla.org", "mozilla.org"));
  Assert.equal(Services.eTLD.getSchemelessSite(uri), "mozilla.org");
});
