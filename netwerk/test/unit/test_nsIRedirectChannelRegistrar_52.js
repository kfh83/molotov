// The redirect interfaces (registrar, redirect result listener, child and
// parent channels, channel event sink) are declared as in Firefox 52; later
// declarations live on the nsI*153 twins.

"use strict";

const { HttpServer } = ChromeUtils.importESModule(
  "resource://testing-common/httpd.sys.mjs"
);

const IIDS_52 = {
  nsIRedirectChannelRegistrar: "{efa36ea2-5b07-46fc-9534-a5acb8b77b72}",
  nsIRedirectResultListener: "{85cd2640-e91e-41ac-bdca-1dbf10dc131e}",
  nsIChildChannel: "{c45b92ae-4f07-41dd-b0ef-aa044eeabb1e}",
  nsIParentChannel: "{e0fc4801-6030-4653-a59f-1fb282bd1a04}",
  nsIChannelEventSink: "{0197720d-37ed-4e75-8956-d0d296e4d8a6}",
};

const TARGET_BODY = "redirect target";

let server;

function httpChannel(path) {
  const chan = NetUtil.newChannel({
    uri: `http://localhost:${server.identity.primaryPort}${path}`,
    loadUsingSystemPrincipal: true,
  });
  chan.loadInfo.QueryInterface(
    Ci.nsILoadInfo153
  ).allowDeprecatedSystemRequests = true;
  return chan;
}

function fakeParentChannel() {
  return {
    QueryInterface: ChromeUtils.generateQI([
      "nsIParentChannel",
      "nsIStreamListener",
      "nsIRequestObserver",
    ]),
  };
}

add_setup(function () {
  server = new HttpServer();
  server.registerPathHandler("/redirect", (request, response) => {
    response.setStatusLine(request.httpVersion, 302, "Found");
    response.setHeader("Location", "/target", false);
  });
  server.registerPathHandler("/target", (request, response) => {
    response.setHeader("Content-Type", "text/plain", false);
    response.write(TARGET_BODY);
  });
  server.start(-1);
  registerCleanupFunction(() => new Promise(resolve => server.stop(resolve)));
});

add_task(function test_iids() {
  for (const [name, iid] of Object.entries(IIDS_52)) {
    Assert.equal(Ci[name].number, iid, name);
    Assert.notEqual(Ci[name + "153"].number, iid, name + "153");
  }
  Assert.equal(
    Ci.nsIParentRedirectingChannel.number,
    "{3ed1d288-5324-46ee-8a98-33ac37d1080b}"
  );
});

add_task(function test_registrar_52() {
  const registrar = Cc["@mozilla.org/redirectchannelregistrar;1"].getService(
    Ci.nsIRedirectChannelRegistrar
  );
  for (const name of [
    "registerChannel153",
    "linkChannels153",
    "getRegisteredChannel153",
    "getParentChannel153",
    "deregisterChannels153",
  ]) {
    Assert.ok(!(name in registrar), name);
  }

  const chan = httpChannel("/target");
  const parent = fakeParentChannel();
  const id = registrar.registerChannel(chan);
  Assert.equal(typeof id, "number");
  Assert.greater(id, 0);
  Assert.less(id, 2 ** 32);
  Assert.notEqual(registrar.registerChannel(httpChannel("/target")), id);
  Assert.equal(registrar.getRegisteredChannel(id), chan);
  Assert.equal(registrar.linkChannels(id, parent), chan);
  Assert.equal(registrar.getParentChannel(id).wrappedJSObject, parent);
  registrar.deregisterChannels(id);
  Assert.throws(
    () => registrar.getRegisteredChannel(id),
    /NS_ERROR_NOT_AVAILABLE/
  );
  Assert.throws(() => registrar.getParentChannel(id), /NS_ERROR_NOT_AVAILABLE/);
});

add_task(function test_registrar_153() {
  const registrar = Cc["@mozilla.org/redirectchannelregistrar;1"]
    .getService(Ci.nsIRedirectChannelRegistrar)
    .QueryInterface(Ci.nsIRedirectChannelRegistrar153);
  const chan = httpChannel("/target");
  const parent = fakeParentChannel();
  const id = 0x123456789;
  registrar.registerChannel153(chan, id, 7);
  Assert.equal(registrar.getRegisteredChannel153(id), chan);
  // Only the owning content process may link.
  Assert.throws(
    () => registrar.linkChannels153(id, 8, parent),
    /NS_ERROR_NOT_AVAILABLE/
  );
  Assert.equal(registrar.linkChannels153(id, 7, parent), chan);
  Assert.equal(registrar.getParentChannel153(id).wrappedJSObject, parent);
  registrar.deregisterChannels153(id);
  Assert.throws(
    () => registrar.getRegisteredChannel153(id),
    /NS_ERROR_NOT_AVAILABLE/
  );
});

add_task(async function test_channel_event_sink_52() {
  const redirects = [];
  const chan = httpChannel("/redirect");
  chan.notificationCallbacks = {
    QueryInterface: ChromeUtils.generateQI([
      "nsIInterfaceRequestor",
      "nsIChannelEventSink",
    ]),
    getInterface(iid) {
      return this.QueryInterface(iid);
    },
    asyncOnChannelRedirect(oldChannel, newChannel, flags, callback) {
      redirects.push({ oldChannel, newChannel, flags });
      callback.onRedirectVerifyCallback(Cr.NS_OK);
    },
  };
  const result = await new Promise(resolve => {
    let data = "";
    chan.asyncOpen(
      {
        QueryInterface: ChromeUtils.generateQI([
          "nsIStreamListener",
          "nsIRequestObserver",
        ]),
        onStartRequest() {},
        onDataAvailable(request, context, stream, offset, count) {
          data += NetUtil.readInputStreamToString(stream, count);
        },
        onStopRequest(request, context, status) {
          resolve({ request, status, data });
        },
      },
      null
    );
  });
  Assert.ok(Components.isSuccessCode(result.status));
  Assert.equal(result.data, TARGET_BODY);
  Assert.equal(redirects.length, 1);
  Assert.equal(redirects[0].oldChannel, chan);
  Assert.equal(redirects[0].newChannel, result.request);
  Assert.ok(redirects[0].flags & Ci.nsIChannelEventSink.REDIRECT_TEMPORARY);
  Assert.equal(
    result.request.QueryInterface(Ci.nsITimedChannel).redirectCount,
    1
  );
  Assert.equal(
    result.request.QueryInterface(Ci.nsIChannel).loadInfo.redirectChain.length,
    1
  );
});
