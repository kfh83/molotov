// nsIInterceptedChannel and nsINetworkInterceptController are declared as in
// Firefox 52; later declarations live on the nsI*153 twins. Channels query
// controllers through nsINetworkInterceptController153 and hand them an
// nsIInterceptedChannel153 that also answers the 52 interface.

"use strict";

const { HttpServer } = ChromeUtils.importESModule(
  "resource://testing-common/httpd.sys.mjs"
);

const IIDS_52 = {
  nsIInterceptedChannel: "{f4b82975-6a86-4cc4-87fe-9a1fd430c86d}",
  nsINetworkInterceptController: "{70d2b4fe-a552-48cd-8d93-1d8437a56b53}",
};

const MEMBERS_52 = [
  "resetInterception",
  "synthesizeStatus",
  "synthesizeHeader",
  "finishSynthesizedResponse",
  "cancel",
  "responseBody",
  "channel",
  "secureUpgradedChannelURI",
];

const REMOTE_BODY = "body from the network";
const SYNTHESIZED_BODY = "body synthesized through the 52 interface";

let server;

function interceptedChannel(path, onIntercept) {
  const chan = NetUtil.newChannel({
    uri: `http://localhost:${server.identity.primaryPort}${path}`,
    loadUsingSystemPrincipal: true,
  });
  chan.loadInfo.QueryInterface(
    Ci.nsILoadInfo153
  ).allowDeprecatedSystemRequests = true;
  chan.notificationCallbacks = {
    QueryInterface: ChromeUtils.generateQI([
      "nsIInterfaceRequestor",
      "nsINetworkInterceptController153",
    ]),
    getInterface(iid) {
      return this.QueryInterface(iid);
    },
    shouldPrepareForIntercept153() {
      return true;
    },
    channelIntercepted153(intercepted) {
      onIntercept(intercepted.QueryInterface(Ci.nsIInterceptedChannel));
    },
  };
  return chan;
}

function load(chan) {
  const result = { data: "" };
  const context = { name: "intercepted context" };
  return new Promise(resolve => {
    chan.asyncOpen(
      {
        QueryInterface: ChromeUtils.generateQI([
          "nsIStreamListener",
          "nsIRequestObserver",
        ]),
        onStartRequest(request, ctx) {
          Assert.equal(ctx.wrappedJSObject, context);
        },
        onDataAvailable(request, ctx, stream, offset, count) {
          result.data += NetUtil.readInputStreamToString(stream, count);
        },
        onStopRequest(request, ctx, status) {
          Assert.equal(ctx.wrappedJSObject, context);
          result.status = status;
          resolve(result);
        },
      },
      context
    );
  });
}

add_setup(function () {
  do_get_profile();
  server = new HttpServer();
  server.registerPathHandler("/body", (request, response) => {
    response.setHeader("Content-Type", "text/plain", false);
    response.write(REMOTE_BODY);
  });
  server.start(-1);
  registerCleanupFunction(() => new Promise(resolve => server.stop(resolve)));
});

add_task(function test_iids() {
  for (const [name, iid] of Object.entries(IIDS_52)) {
    Assert.equal(Ci[name].number, iid, name);
    Assert.notEqual(Ci[name + "153"].number, iid, name + "153");
  }
});

add_task(async function test_synthesize_52() {
  let seen;
  const chan = interceptedChannel("/body", intercepted => {
    seen = intercepted;
    for (const name of MEMBERS_52) {
      Assert.ok(name in intercepted, name);
    }
    Assert.ok(intercepted.channel instanceof Ci.nsIChannel);
    Assert.equal(intercepted.secureUpgradedChannelURI.scheme, "http");

    intercepted.synthesizeStatus(200, "OK");
    intercepted.synthesizeHeader("Content-Type", "text/plain");
    const body = intercepted.responseBody;
    body.write(SYNTHESIZED_BODY, SYNTHESIZED_BODY.length);
    body.close();
    intercepted.finishSynthesizedResponse("");
  });
  const result = await load(chan);
  Assert.ok(seen);
  Assert.ok(Components.isSuccessCode(result.status));
  Assert.equal(result.data, SYNTHESIZED_BODY);

  // The same object implements the 153 declaration.
  const intercepted153 = seen.QueryInterface(Ci.nsIInterceptedChannel153);
  Assert.equal(typeof intercepted153.startSynthesizedResponse, "function");
  Assert.equal(typeof intercepted153.resetInterception153, "function");
  Assert.equal(typeof intercepted153.cancelInterception, "function");
});

add_task(async function test_reset_interception_52() {
  const chan = interceptedChannel("/body", intercepted =>
    intercepted.resetInterception()
  );
  const result = await load(chan);
  Assert.ok(Components.isSuccessCode(result.status));
  Assert.equal(result.data, REMOTE_BODY);
});

add_task(async function test_cancel_52() {
  const chan = interceptedChannel("/body", intercepted =>
    intercepted.cancel(Cr.NS_BINDING_ABORTED)
  );
  const result = await load(chan);
  Assert.equal(result.status, Cr.NS_BINDING_ABORTED);
  Assert.equal(result.data, "");
});

add_task(async function test_synthesize_153() {
  const chan = interceptedChannel("/body", intercepted => {
    const intercepted153 = intercepted.QueryInterface(
      Ci.nsIInterceptedChannel153
    );
    const body = Cc["@mozilla.org/io/string-input-stream;1"].createInstance(
      Ci.nsIStringInputStream153
    );
    body.setByteStringData(SYNTHESIZED_BODY);
    intercepted153.synthesizeHeader("Content-Type", "text/plain");
    intercepted153.startSynthesizedResponse(body, null, null, "", false);
    intercepted153.finishSynthesizedResponse153();
  });
  const result = await load(chan);
  Assert.ok(Components.isSuccessCode(result.status));
  Assert.equal(result.data, SYNTHESIZED_BODY);
});
