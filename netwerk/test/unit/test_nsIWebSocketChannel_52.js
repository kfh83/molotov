/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

// nsIWebSocketChannel and nsIWebSocketListener are declared as in Firefox 52;
// the later declarations live on as nsIWebSocketChannel153 and
// nsIWebSocketListener153, which the same channel objects implement.

"use strict";

const url = "ws://localhost";

function makeChannel() {
  const chan = Cc["@mozilla.org/network/protocol;1?name=ws"].createInstance(
    Ci.nsIWebSocketChannel
  );
  chan.initLoadInfo(
    null, // aLoadingNode
    Services.scriptSecurityManager.getSystemPrincipal(),
    null, // aTriggeringPrincipal
    Ci.nsILoadInfo.SEC_ALLOW_CROSS_ORIGIN_DATA_IS_NULL,
    Ci.nsIContentPolicy.TYPE_WEBSOCKET
  );
  return chan;
}

function makeListener(iface, onStop) {
  return {
    onAcknowledge() {},
    onBinaryMessageAvailable() {},
    onMessageAvailable() {},
    onServerClose() {},
    onStart() {
      Assert.ok(false, "onStart is not called when a connection fails");
    },
    onStop,
    QueryInterface: ChromeUtils.generateQI([iface]),
  };
}

async function whileOffline(fn) {
  const offline = Services.io.offline;
  Services.io.offline = true;
  try {
    return await fn();
  } finally {
    Services.io.offline = offline;
  }
}

add_task(function test_iids() {
  Assert.equal(
    Ci.nsIWebSocketChannel.number,
    "{ce71d028-322a-4105-a947-a894689b52bf}"
  );
  Assert.notEqual(
    Ci.nsIWebSocketChannel153.number,
    Ci.nsIWebSocketChannel.number
  );
  Assert.equal(
    Ci.nsIWebSocketListener.number,
    "{d74c96b2-65b3-4e39-9e39-c577de5d7a73}"
  );
  Assert.notEqual(
    Ci.nsIWebSocketListener153.number,
    Ci.nsIWebSocketListener.number
  );

  Assert.equal(Ci.nsIWebSocketChannel.CLOSE_NORMAL, 1000);
  Assert.equal(Ci.nsIWebSocketChannel.CLOSE_TLS_FAILED, 1015);
  Assert.ok(!("CLOSE_NORMAL" in Ci.nsIWebSocketChannel153));
});

add_task(function test_channel_members_52() {
  const chan = makeChannel();
  Assert.ok(!("httpChannelId" in chan));
  Assert.ok(!("asyncOpen153" in chan));
  Assert.ok(!("initLoadInfo153" in chan));
  Assert.ok(!("securityInfo153" in chan));
  Assert.ok("asyncOpen" in chan);
  Assert.ok("initLoadInfo" in chan);
  Assert.ok("securityInfo" in chan);
  Assert.ok("setServerParameters" in chan);
  Assert.ok(chan.loadInfo);
  Assert.equal(chan.securityInfo, null);
  Assert.ok(chan.serial > 0);

  chan.pingInterval = 5;
  Assert.equal(chan.pingInterval, 5);
  chan.protocol = "chat";
  Assert.equal(chan.protocol, "chat");

  Assert.ok(chan instanceof Ci.nsIWebSocketChannel153);
  Assert.ok("httpChannelId" in chan);
  Assert.ok("asyncOpen153" in chan);
  Assert.ok("securityInfo153" in chan);
  Assert.equal(chan.httpChannelId, 0);
  Assert.equal(chan.securityInfo153, null);
  Assert.equal(chan.protocol, "chat");
});

add_task(async function test_asyncOpen_52_listener() {
  const chan = makeChannel();
  const ctx = {};
  ctx.wrappedJSObject = ctx;

  const [context, status] = await whileOffline(
    () =>
      new Promise(resolve => {
        const listener = makeListener("nsIWebSocketListener", (aCtx, aStatus) =>
          resolve([aCtx, aStatus])
        );
        Assert.ok(!("onError" in listener));
        chan.asyncOpen(Services.io.newURI(url), url, 0, listener, ctx);
      })
  );
  Assert.equal(context.wrappedJSObject, ctx);
  Assert.notEqual(status, Cr.NS_OK);

  Assert.throws(
    () =>
      chan.asyncOpen(
        Services.io.newURI(url),
        url,
        0,
        makeListener("nsIWebSocketListener", () => {}),
        null
      ),
    /NS_ERROR_ALREADY_OPENED/
  );
});

add_task(async function test_asyncOpen153_listener153() {
  const chan = makeChannel().QueryInterface(Ci.nsIWebSocketChannel153);
  const status = await whileOffline(
    () =>
      new Promise(resolve => {
        const listener = makeListener("nsIWebSocketListener153", (aCtx, aStatus) =>
          resolve(aStatus)
        );
        listener.onError = () => {};
        chan.asyncOpen153(Services.io.newURI(url), url, {}, 0, listener, null);
      })
  );
  Assert.notEqual(status, Cr.NS_OK);
});
