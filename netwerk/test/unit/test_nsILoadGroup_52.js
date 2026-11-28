// nsILoadGroup and nsIRequestContext are declared as in Firefox 52; later
// declarations live on nsILoadGroup153 / nsIRequestContext153, which the same
// objects implement.

"use strict";

const IIDS_52 = {
  nsILoadGroup: "{f0c87725-7a35-463c-9ceb-2c07f23406cc}",
  nsIRequestContext: "{658e3e6e-8633-4b1a-8d66-fa9f72293e63}",
};

function newLoadGroup() {
  return Cc["@mozilla.org/network/load-group;1"].createInstance(
    Ci.nsILoadGroup
  );
}

function openInGroup(loadGroup, spec) {
  const chan = NetUtil.newChannel({ uri: spec, loadUsingSystemPrincipal: true });
  chan.loadGroup = loadGroup;
  return new Promise((resolve, reject) => {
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
        resolve(chan);
      },
    });
  });
}

add_task(function test_iids() {
  for (const [name, iid] of Object.entries(IIDS_52)) {
    Assert.equal(Ci[name].number, iid, name);
  }
  Assert.notEqual(Ci.nsILoadGroup153.number, IIDS_52.nsILoadGroup);
});

add_task(function test_load_group_shape() {
  const loadGroup = newLoadGroup();
  for (const name of [
    "groupObserver153",
    "totalKeepAliveBytes",
    "isBrowsingContextDiscarded",
    "requestContextID",
    "cancelWithReason",
    "canceledReason",
    "getTRRMode",
  ]) {
    Assert.ok(!(name in loadGroup), name);
  }
  for (const name of [
    "groupObserver",
    "userAgentOverrideCache",
    "defaultLoadRequest",
    "addRequest",
    "removeRequest",
    "requests",
    "activeCount",
    "notificationCallbacks",
    "defaultLoadFlags",
  ]) {
    Assert.ok(name in loadGroup, name);
  }
  Assert.equal(loadGroup.activeCount, 0);
  Assert.ok(!loadGroup.requests.hasMoreElements());
  Assert.equal(loadGroup.userAgentOverrideCache, "");
  loadGroup.userAgentOverrideCache = "Mozilla/5.0 (52)";
  Assert.equal(loadGroup.userAgentOverrideCache, "Mozilla/5.0 (52)");
  loadGroup.defaultLoadFlags = Ci.nsIRequest.LOAD_BACKGROUND;
  Assert.equal(loadGroup.defaultLoadFlags, Ci.nsIRequest.LOAD_BACKGROUND);

  const loadGroup153 = loadGroup.QueryInterface(Ci.nsILoadGroup153);
  Assert.equal(loadGroup153.totalKeepAliveBytes, 0);
  Assert.ok(!loadGroup153.isBrowsingContextDiscarded);
  Assert.equal(typeof loadGroup153.requestContextID, "number");
  Assert.greater(loadGroup153.requestContextID, 0);
  Assert.ok(loadGroup.QueryInterface(Ci.nsIRequest153).cancelWithReason);
});

add_task(async function test_group_observer_52() {
  const loadGroup = newLoadGroup();
  const events = [];
  let stopped;
  const observer = {
    QueryInterface: ChromeUtils.generateQI([
      "nsIRequestObserver",
      "nsISupportsWeakReference",
    ]),
    onStartRequest(request, context) {
      Assert.equal(context, null);
      events.push(["start", request, loadGroup.activeCount]);
    },
    onStopRequest(request, context, status) {
      Assert.equal(context, null);
      events.push(["stop", request, status]);
      stopped();
    },
  };
  const groupStopped = new Promise(resolve => (stopped = resolve));
  loadGroup.groupObserver = observer;
  Assert.equal(loadGroup.groupObserver.wrappedJSObject, observer);

  const [chan] = await Promise.all([
    openInGroup(loadGroup, "data:text/plain,group52"),
    groupStopped,
  ]);
  Assert.equal(events.length, 2);
  Assert.equal(events[0][0], "start");
  Assert.equal(events[0][1], chan);
  Assert.equal(events[0][2], 1);
  Assert.equal(events[1][0], "stop");
  Assert.equal(events[1][1], chan);
  Assert.ok(Components.isSuccessCode(events[1][2]));
  Assert.equal(loadGroup.activeCount, 0);
});

add_task(async function test_group_observer_153() {
  const loadGroup = newLoadGroup().QueryInterface(Ci.nsILoadGroup153);
  const events = [];
  let stopped;
  const observer = {
    QueryInterface: ChromeUtils.generateQI([
      "nsIRequestObserver153",
      "nsISupportsWeakReference",
    ]),
    onStartRequest153(request) {
      events.push(["start", request]);
    },
    onStopRequest153(request, status) {
      events.push(["stop", request, status]);
      stopped();
    },
  };
  const groupStopped = new Promise(resolve => (stopped = resolve));
  loadGroup.groupObserver153 = observer;
  Assert.equal(loadGroup.groupObserver153.wrappedJSObject, observer);

  const [chan] = await Promise.all([
    openInGroup(loadGroup, "data:text/plain,group153"),
    groupStopped,
  ]);
  Assert.deepEqual(
    events.map(e => e[0]),
    ["start", "stop"]
  );
  Assert.equal(events[0][1], chan);
  Assert.ok(Components.isSuccessCode(events[1][2]));
});

add_task(async function test_group_observer_153_seen_through_52() {
  const loadGroup = newLoadGroup();
  const observer = {
    QueryInterface: ChromeUtils.generateQI([
      "nsIRequestObserver153",
      "nsISupportsWeakReference",
    ]),
    onStartRequest153() {},
    onStopRequest153() {},
  };
  loadGroup.QueryInterface(Ci.nsILoadGroup153).groupObserver153 = observer;
  // The 52 getter hands back a 52 observer forwarding to the 153 one.
  const observer52 = loadGroup.QueryInterface(Ci.nsILoadGroup).groupObserver;
  Assert.ok(observer52);
  Assert.equal(typeof observer52.onStartRequest, "function");
});
