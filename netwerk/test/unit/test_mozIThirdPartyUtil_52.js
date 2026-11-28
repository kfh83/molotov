// mozIThirdPartyUtil is declared as in Firefox 52, with a scriptable
// one-argument getTopWindowForChannel. The later declaration lives on as
// mozIThirdPartyUtil153 (getPrincipalFromWindow, the noscript
// getTopWindowForChannel taking the URI being loaded, analyzeChannel),
// implemented by the same service.

"use strict";

function uri(spec) {
  return Services.io.newURI(spec);
}

function run_test() {
  Assert.equal(
    Ci.mozIThirdPartyUtil.number,
    "{fd82700e-ffb4-4932-b7d6-08f0b5697dda}"
  );
  Assert.notEqual(
    Ci.mozIThirdPartyUtil153.number,
    Ci.mozIThirdPartyUtil.number
  );

  // A fresh wrapper reached through the 52 interface only.
  const util = Cc["@mozilla.org/thirdpartyutil;1"].getService(
    Ci.mozIThirdPartyUtil
  );
  Assert.ok("getTopWindowForChannel" in util);
  Assert.ok(!("getPrincipalFromWindow" in util));

  Assert.ok(
    !util.isThirdPartyURI(
      uri("http://mail.google.com/"),
      uri("http://images.google.com/")
    )
  );
  Assert.ok(
    util.isThirdPartyURI(
      uri("http://mail.google.com/"),
      uri("http://mail.yahoo.com/")
    )
  );
  Assert.equal(util.getBaseDomain(uri("http://www.bbc.co.uk/")), "bbc.co.uk");

  // A channel without notification callbacks has no window. 52 returns
  // NS_ERROR_INVALID_ARG, reported under its alias NS_ERROR_ILLEGAL_VALUE.
  const channel = NetUtil.newChannel({
    uri: "http://example.com/",
    loadUsingSystemPrincipal: true,
  });
  Assert.throws(
    () => util.getTopWindowForChannel(channel),
    /NS_ERROR_ILLEGAL_VALUE/
  );

  Assert.ok(util instanceof Ci.mozIThirdPartyUtil153);
  Assert.ok("getPrincipalFromWindow" in util);
  // The later getTopWindowForChannel is noscript; script keeps the 52 one.
  Assert.throws(
    () => util.getTopWindowForChannel(channel),
    /NS_ERROR_ILLEGAL_VALUE/
  );
}
