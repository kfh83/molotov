/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

// nsIWebSocketEventService and nsIWebSocketEventListener are declared as in
// Firefox 52; the later declarations live on as nsIWebSocketEventService153
// (sendMessage, hasListenerFor) and nsIWebSocketEventListener153
// (webSocketOpened with the http channel id).

"use strict";

function makeListener(iface) {
  return {
    webSocketCreated() {},
    webSocketOpened() {},
    webSocketMessageAvailable() {},
    webSocketClosed() {},
    frameReceived() {},
    frameSent() {},
    QueryInterface: ChromeUtils.generateQI([iface]),
  };
}

add_task(function test_iids() {
  Assert.equal(
    Ci.nsIWebSocketEventService.number,
    "{b89d1b90-2cf3-4d8f-ac21-5aedfb25c760}"
  );
  Assert.notEqual(
    Ci.nsIWebSocketEventService153.number,
    Ci.nsIWebSocketEventService.number
  );
  Assert.equal(
    Ci.nsIWebSocketEventListener.number,
    "{e7c005ab-e694-489b-b741-96db43ffb16f}"
  );
  Assert.notEqual(
    Ci.nsIWebSocketEventListener153.number,
    Ci.nsIWebSocketEventListener.number
  );

  Assert.equal(Ci.nsIWebSocketEventListener.TYPE_STRING, 0);
  Assert.equal(Ci.nsIWebSocketEventListener.TYPE_BLOB, 1);
  Assert.equal(Ci.nsIWebSocketEventListener.TYPE_ARRAYBUFFER, 2);
  Assert.ok(!("TYPE_BLOB" in Ci.nsIWebSocketEventListener153));
});

add_task(function test_service() {
  const innerWindowID = 52;
  const service = Cc["@mozilla.org/websocketevent/service;1"].getService(
    Ci.nsIWebSocketEventService
  );
  Assert.ok("addListener" in service);
  Assert.ok("removeListener" in service);
  Assert.ok(!("hasListenerFor" in service));
  Assert.ok(!("sendMessage" in service));
  Assert.ok(!("addListener153" in service));

  const listener52 = makeListener("nsIWebSocketEventListener");
  service.addListener(innerWindowID, listener52);

  Assert.ok(service instanceof Ci.nsIWebSocketEventService153);
  Assert.ok("hasListenerFor" in service);
  Assert.ok("addListener153" in service);
  Assert.ok(service.hasListenerFor(innerWindowID));

  const listener153 = makeListener("nsIWebSocketEventListener153");
  service.addListener153(innerWindowID, listener153);

  service.removeListener(innerWindowID, listener52);
  Assert.ok(service.hasListenerFor(innerWindowID));
  Assert.throws(
    () => service.removeListener(innerWindowID, listener52),
    /NS_ERROR_FAILURE/
  );

  service.removeListener153(innerWindowID, listener153);
  Assert.ok(!service.hasListenerFor(innerWindowID));

  Assert.throws(
    () => service.sendMessage(1, "hello"),
    /NS_ERROR_NOT_AVAILABLE/
  );
});
