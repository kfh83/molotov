/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

// nsIHttpChannel, nsIHttpChannelInternal and nsIHttpUpgradeListener are
// declared as in Firefox 52; the later declarations live on as the 153 twins,
// which the same channel objects implement. Also covers the 52 behaviors
// around them: "http-on-useragent-request", the negotiate authenticator
// contract and the URL userpass confirmation strings.

"use strict";

const { HttpServer } = ChromeUtils.importESModule(
  "resource://testing-common/httpd.sys.mjs"
);

const ios = Cc["@mozilla.org/network/io-service;1"].getService(
  Ci.nsIIOService
);
const ReferrerInfo = Components.Constructor(
  "@mozilla.org/referrer-info;1",
  "nsIReferrerInfo",
  "init"
);

let server;

function baseURL() {
  return `http://localhost:${server.identity.primaryPort}`;
}

// A fresh channel whose wrapper has only seen the 52 nsIChannel.
function makeChannel(path = "/") {
  return ios.newChannelFromURI2(
    ios.newURI(baseURL() + path),
    null,
    Services.scriptSecurityManager.getSystemPrincipal(),
    null,
    Ci.nsILoadInfo.SEC_ALLOW_CROSS_ORIGIN_DATA_IS_NULL,
    Ci.nsIContentPolicy.TYPE_OTHER
  );
}

add_setup(function () {
  server = new HttpServer();
  server.registerPathHandler("/ua", (request, response) => {
    response.setHeader("Content-Type", "text/plain", false);
    response.write(
      request.hasHeader("User-Agent") ? request.getHeader("User-Agent") : ""
    );
  });
  server.start(-1);
  registerCleanupFunction(() => new Promise(resolve => server.stop(resolve)));
});

add_task(function test_iids() {
  Assert.equal(
    Ci.nsIHttpChannel.number,
    "{c5a4a073-4539-49c7-a3f2-cec3f0619c6c}"
  );
  Assert.equal(
    Ci.nsIHttpChannelInternal.number,
    "{4e28263d-1e03-46f4-aa5c-9512f91957f9}"
  );
  Assert.equal(
    Ci.nsIHttpUpgradeListener.number,
    "{5b515449-ab64-4dba-b3cd-da8fc2f83064}"
  );
  for (let name of [
    "nsIHttpChannel",
    "nsIHttpChannelInternal",
    "nsIHttpUpgradeListener",
  ]) {
    Assert.ok(Ci[name + "153"], name + "153");
    Assert.notEqual(Ci[name + "153"].number, Ci[name].number, name);
  }
});

add_task(function test_constants() {
  Assert.equal(Ci.nsIHttpChannel.REFERRER_POLICY_UNSET, 4294967295);
  Assert.equal(Ci.nsIHttpChannel.REFERRER_POLICY_NO_REFERRER_WHEN_DOWNGRADE, 0);
  Assert.equal(Ci.nsIHttpChannel.REFERRER_POLICY_NO_REFERRER, 1);
  Assert.equal(Ci.nsIHttpChannel.REFERRER_POLICY_UNSAFE_URL, 4);
  Assert.equal(Ci.nsIHttpChannel.REFERRER_POLICY_STRICT_ORIGIN_WHEN_XORIGIN, 7);
  Assert.ok(!("REFERRER_POLICY_UNSET" in Ci.nsIHttpChannel153));

  Assert.equal(Ci.nsIHttpChannelInternal.CORS_MODE_SAME_ORIGIN, 0);
  Assert.equal(Ci.nsIHttpChannelInternal.CORS_MODE_NAVIGATE, 3);
  Assert.ok(!("CORS_MODE_CORS" in Ci.nsIHttpChannelInternal153));
  Assert.ok(!("TLS_FLAG_CONFIGURE_AS_RETRY" in Ci.nsIHttpChannelInternal));
  Assert.ok("TLS_FLAG_CONFIGURE_AS_RETRY" in Ci.nsIHttpChannelInternal153);
});

add_task(function test_http_channel_members() {
  let chan = makeChannel().QueryInterface(Ci.nsIHttpChannel);

  // 52-only members.
  for (let name of [
    "referrer",
    "referrerPolicy",
    "setReferrerWithPolicy",
    "allowPipelining",
    "isPrivateResponse",
    "channelId",
    "requestMethod",
    "getResponseHeader",
  ]) {
    Assert.ok(name in chan, `52 nsIHttpChannel has ${name}`);
  }
  // 153-only members are absent from the 52 interface.
  for (let name of [
    "referrerInfo",
    "browserId",
    "requestSize",
    "upgradeToSecure",
    "setNewReferrerInfo",
    "channelId153",
    "documentCharacterSet",
  ]) {
    Assert.ok(!(name in chan), `52 nsIHttpChannel lacks ${name}`);
  }

  let chan153 = chan.QueryInterface(Ci.nsIHttpChannel153);
  Assert.ok("referrerInfo" in chan153);
  Assert.ok("browserId" in chan153);
  Assert.equal(typeof chan153.channelId153, "number");
});

add_task(function test_referrer_52() {
  let chan = makeChannel().QueryInterface(Ci.nsIHttpChannel);
  Assert.equal(chan.referrer, null);
  Assert.equal(
    chan.referrerPolicy,
    Ci.nsIHttpChannel.REFERRER_POLICY_NO_REFERRER_WHEN_DOWNGRADE
  );

  let referrer = ios.newURI("http://example.com/page.html");
  chan.setReferrerWithPolicy(
    referrer,
    Ci.nsIHttpChannel.REFERRER_POLICY_UNSAFE_URL
  );
  Assert.equal(
    chan.referrerPolicy,
    Ci.nsIHttpChannel.REFERRER_POLICY_UNSAFE_URL
  );

  let info = chan.QueryInterface(Ci.nsIHttpChannel153).referrerInfo;
  Assert.equal(info.originalReferrer.spec, referrer.spec);
  Assert.equal(info.referrerPolicy, Ci.nsIReferrerInfo.UNSAFE_URL);
  // The 52 referrer is the referrer after the policy was applied.
  Assert.equal(
    chan.referrer ? chan.referrer.spec : "",
    info.computedReferrerSpec
  );

  // Setting the referrer alone keeps the policy.
  chan.referrer = ios.newURI("http://example.com/other.html");
  Assert.equal(
    chan.referrerPolicy,
    Ci.nsIHttpChannel.REFERRER_POLICY_UNSAFE_URL
  );

  chan.setReferrerWithPolicy(
    referrer,
    Ci.nsIHttpChannel.REFERRER_POLICY_NO_REFERRER
  );
  Assert.equal(
    chan.referrerPolicy,
    Ci.nsIHttpChannel.REFERRER_POLICY_NO_REFERRER
  );
  Assert.equal(chan.referrer, null);

  // 52's unset policy is the empty one; the 153 channel resolves an empty
  // policy to the default when it computes the referrer, so compare with a
  // channel given an empty policy through the 153 interface.
  chan.setReferrerWithPolicy(referrer, Ci.nsIHttpChannel.REFERRER_POLICY_UNSET);
  let emptyChan = makeChannel().QueryInterface(Ci.nsIHttpChannel153);
  emptyChan.referrerInfo = new ReferrerInfo(
    Ci.nsIReferrerInfo.EMPTY,
    true,
    referrer
  );
  let unsetInfo = chan.QueryInterface(Ci.nsIHttpChannel153).referrerInfo;
  Assert.equal(
    unsetInfo.referrerPolicy,
    emptyChan.referrerInfo.referrerPolicy
  );
  Assert.equal(
    unsetInfo.computedReferrerSpec,
    emptyChan.referrerInfo.computedReferrerSpec
  );

  Assert.throws(
    () => chan.setReferrerWithPolicy(referrer, 8),
    /NS_ERROR_ILLEGAL_VALUE/ // NS_ERROR_INVALID_ARG's alias
  );
});

add_task(function test_misc_52_members() {
  let chan = makeChannel().QueryInterface(Ci.nsIHttpChannel);

  Assert.equal(typeof chan.channelId, "string");
  Assert.equal(
    chan.channelId,
    String(chan.QueryInterface(Ci.nsIHttpChannel153).channelId153)
  );

  // HTTP pipelining no longer exists.
  Assert.equal(chan.allowPipelining, false);
  chan.allowPipelining = true;

  Assert.throws(() => chan.isPrivateResponse(), /NS_ERROR_NOT_AVAILABLE/);
});

add_task(function test_http_channel_internal_52() {
  let chan = makeChannel().QueryInterface(Ci.nsIHttpChannelInternal);

  for (let name of [
    "setCookie",
    "setupFallbackChannel",
    "canceled",
    "apiRedirectToURI",
    "forceIntercepted",
    "responseSynthesized",
    "corsMode",
    "networkInterfaceId",
    "integrityMetadata",
    "HTTPUpgrade",
  ]) {
    Assert.ok(name in chan, `52 nsIHttpChannelInternal has ${name}`);
  }
  for (let name of [
    "setCookieHeaders",
    "HTTPUpgrade153",
    "allowHttp3",
    "tlsFlags",
    "setResponseOverride",
  ]) {
    Assert.ok(!(name in chan), `52 nsIHttpChannelInternal lacks ${name}`);
  }

  Assert.equal(chan.corsMode, Ci.nsIHttpChannelInternal.CORS_MODE_NO_CORS);
  chan.corsMode = Ci.nsIHttpChannelInternal.CORS_MODE_CORS;
  Assert.equal(chan.corsMode, Ci.nsIHttpChannelInternal.CORS_MODE_CORS);
  // NS_ERROR_INVALID_ARG, reported under its alias NS_ERROR_ILLEGAL_VALUE.
  Assert.throws(() => (chan.corsMode = 4), /NS_ERROR_ILLEGAL_VALUE/);

  Assert.equal(chan.networkInterfaceId, "");
  Assert.equal(chan.integrityMetadata, "");
  Assert.equal(chan.responseSynthesized, false);
  Assert.equal(chan.canceled, false);
  Assert.throws(() => chan.forceIntercepted(1), /NS_ERROR_NOT_IMPLEMENTED/);
  Assert.throws(
    () => chan.setupFallbackChannel("key"),
    /NS_ERROR_NOT_IMPLEMENTED/
  );

  Assert.equal(chan.apiRedirectToURI, null);
  let target = ios.newURI(baseURL() + "/redirected");
  chan.QueryInterface(Ci.nsIHttpChannel).redirectTo(target);
  Assert.equal(chan.apiRedirectToURI.spec, target.spec);

  // A 52 script upgrade listener is accepted.
  chan.HTTPUpgrade("x-test", {
    onTransportAvailable() {},
    QueryInterface: ChromeUtils.generateQI(["nsIHttpUpgradeListener"]),
  });

  let internal153 = chan.QueryInterface(Ci.nsIHttpChannelInternal153);
  Assert.ok("HTTPUpgrade153" in internal153);
  Assert.ok("setCookieHeaders" in internal153);
});

function openAndRead(chan) {
  return new Promise(resolve => {
    let data = "";
    chan.asyncOpen2({
      onStartRequest() {},
      onDataAvailable(request, context, stream, offset, count) {
        data += NetUtil.readInputStreamToString(stream, count);
      },
      onStopRequest(request, context, status) {
        resolve({ status, data });
      },
      QueryInterface: ChromeUtils.generateQI(["nsIStreamListener"]),
    });
  });
}

add_task(async function test_useragent_request_topic() {
  let notified = [];
  let observer = {
    observe(subject, topic) {
      let http = subject.QueryInterface(Ci.nsIHttpChannel);
      notified.push(http.URI.spec);
      http.setRequestHeader("User-Agent", "molotov-52-test", false);
    },
  };
  Services.obs.addObserver(observer, "http-on-useragent-request");
  try {
    let chan = makeChannel("/ua").QueryInterface(Ci.nsIHttpChannel);
    // A subresource without a User-Agent asks the observers for one.
    chan.setRequestHeader("User-Agent", "", false);
    let { status, data } = await openAndRead(chan);
    Assert.equal(status, Cr.NS_OK);
    Assert.deepEqual(notified, [baseURL() + "/ua"]);
    Assert.equal(data, "molotov-52-test");

    // A subresource with a User-Agent keeps it, as in 52.
    notified = [];
    let chan2 = makeChannel("/ua").QueryInterface(Ci.nsIHttpChannel);
    ({ status, data } = await openAndRead(chan2));
    Assert.equal(status, Cr.NS_OK);
    Assert.deepEqual(notified, []);
    Assert.notEqual(data, "molotov-52-test");
  } finally {
    Services.obs.removeObserver(observer, "http-on-useragent-request");
  }
});

add_task(function test_negotiate_authenticator_contract() {
  const contract = "@mozilla.org/network/http-authenticator;1?scheme=negotiate";
  Assert.ok(contract in Cc);
  Assert.equal(
    Cc[contract].number,
    "{75c80fd0-accb-432c-af59-ec60668c3990}"
  );
  let auth = Cc[contract].getService(Ci.nsIHttpAuthenticator);
  Assert.ok(auth instanceof Ci.nsIHttpAuthenticator);
  // The 153 twin is native-only, as the host declared it.
  Assert.ok(!("nsIHttpAuthenticator153" in Ci));
  Assert.equal(typeof auth.authFlags, "number");
});

add_task(function test_userpass_confirmation_strings() {
  let bundle = Services.strings.createBundle(
    "chrome://necko/locale/necko.properties"
  );
  Assert.equal(
    bundle.formatStringFromName153("SuperfluousAuth", ["example.com", "user"]),
    "You are about to log in to the site “example.com” with the username " +
      "“user”, but the website does not require authentication. This may " +
      "be an attempt to trick you.\n\nIs “example.com” the site you want " +
      "to visit?"
  );
  Assert.equal(
    bundle.formatStringFromName153("AutomaticAuth", ["example.com", "user"]),
    "You are about to log in to the site “example.com” with the username " +
      "“user”."
  );
  Assert.equal(Services.prefs.getIntPref("network.http.phishy-userpass-length", 1), 1);
});
