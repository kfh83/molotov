/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

// The 52 protocol proxy, proxy info, filter, system proxy settings, dashboard
// and network link interfaces beside their 153 twins.

"use strict";

const PPS_CONTRACT = "@mozilla.org/network/protocol-proxy-service;1";

function resolve(pps, spec) {
  let channel = NetUtil.newChannel({
    uri: spec,
    loadUsingSystemPrincipal: true,
  });
  return new Promise(done => {
    pps.asyncResolve(channel, 0, {
      onProxyAvailable(req, chan, pi) {
        done(pi);
      },
    });
  });
}

add_task(function test_iids() {
  const iids = {
    nsIProtocolProxyService: "{ef57c8b6-e09d-4cd4-9222-2a5d2402e15d}",
    nsIProtocolProxyService2: "{b2e5b2c0-e21e-4845-b336-be6d60a38951}",
    nsIProtocolProxyFilter: "{f424abd3-32b4-456c-9f45-b7e3376cb0d1}",
    nsIProtocolProxyChannelFilter: "{245b0880-82c5-4e6e-be6d-bc586aa55a90}",
    nsIProxyInfo: "{63fff172-2564-4138-96c6-3ae7d245fbed}",
    nsISystemProxySettings: "{971591cd-277e-409a-bbf6-0a79879cd307}",
    nsIDashboard: "{c79eb3c6-091a-45a6-8544-5a8d1ab79537}",
    NetDashboardCallback: "{19d7f24f-a95a-4fd9-87e2-d96e9e4b1f6d}",
    nsINetworkLinkService: "{103e5293-77b3-4b70-af59-6e9e4a1f994a}",
    nsIListNetworkAddressesListener: "{c4bdaac1-3ab1-4fdb-9a16-17cbed794603}",
  };
  for (let [name, iid] of Object.entries(iids)) {
    Assert.equal(Ci[name].number, iid, `${name} keeps the 52 IID`);
    Assert.ok(name + "153" in Ci || name == "NetDashboardCallback");
    if (name + "153" in Ci) {
      Assert.notEqual(Ci[name + "153"].number, iid, `${name}153 is distinct`);
    }
  }
  Assert.ok(!("nsINetDashboardCallback" in Ci));
  Assert.ok("nsIProtocolProxyService2153" in Ci);

  Assert.equal(Ci.nsINetworkLinkService.LINK_TYPE_2G, 5);
  Assert.equal(Ci.nsINetworkLinkService.LINK_TYPE_4G, 7);
  Assert.ok(!("LINK_TYPE_MOBILE" in Ci.nsINetworkLinkService));
  Assert.equal(Ci.nsINetworkLinkService153.LINK_TYPE_MOBILE, 9);
  Assert.ok(!("SOCKS_V4" in Ci.nsIProxyInfo));
  Assert.equal(Ci.nsIProxyInfo153.SOCKS_V5, 5);
});

add_task(function test_service_52_members() {
  let pps = Cc[PPS_CONTRACT].getService(Ci.nsIProtocolProxyService);
  for (let name of [
    "newMASQUEProxyInfo",
    "hasProxyFilterRegistered",
    "addProxyConfigCallback",
    "asyncResolve153",
    "newProxyInfo153",
    "registerFilter153",
  ]) {
    Assert.ok(!(name in pps), `52 service lacks ${name}`);
  }
  Assert.ok("asyncResolve" in pps);
  Assert.ok("registerChannelFilter" in pps);

  // 52 newProxyInfo: type, host, port, flags, failover timeout, failover.
  let pi = pps.newProxyInfo("http", "proxy52.example", 8080, 0, 10, null);
  Assert.ok(!("sourceId" in pi));
  Assert.ok(!("connectionIsolationKey" in pi));
  Assert.equal(pi.host, "proxy52.example");
  Assert.equal(pi.port, 8080);
  Assert.equal(pi.type, "http");
  Assert.equal(pi.failoverTimeout, 10);

  let auth = pps.newProxyInfoWithAuth(
    "socks",
    "socks52.example",
    1080,
    "user",
    "pass",
    0,
    10,
    pi
  );
  Assert.equal(auth.username, "user");
  Assert.equal(auth.failoverProxy.host, "proxy52.example");

  let pi153 = pi.QueryInterface(Ci.nsIProxyInfo153);
  Assert.equal(pi153.connectionIsolationKey, "");
  pi153.sourceId = "source";
  Assert.equal(pi153.sourceId, "source");

  let pps153 = pps.QueryInterface(Ci.nsIProtocolProxyService153);
  Assert.equal(pps153.hasProxyFilterRegistered, false);
  let info = pps153.newProxyInfo153(
    "https",
    "proxy153.example",
    443,
    "Basic abc",
    "isolation",
    0,
    10,
    null
  );
  info.QueryInterface(Ci.nsIProxyInfo153);
  Assert.equal(info.proxyAuthorizationHeader, "Basic abc");
  Assert.equal(info.connectionIsolationKey, "isolation");
  Assert.ok(pps instanceof Ci.nsIProtocolProxyService2153);
});

add_task(async function test_filters() {
  let pps = Cc[PPS_CONTRACT].getService(Ci.nsIProtocolProxyService);

  // 52 filters return their proxy.
  let filter = {
    QueryInterface: ChromeUtils.generateQI(["nsIProtocolProxyFilter"]),
    applyFilter(service, uri) {
      Assert.ok(service instanceof Ci.nsIProtocolProxyService);
      Assert.equal(uri.host, "www.mozilla.org");
      return service.newProxyInfo("http", "filter52.example", 3128, 0, 10, null);
    },
  };
  pps.registerFilter(filter, 0);
  let pi = await resolve(pps, "http://www.mozilla.org/");
  pps.unregisterFilter(filter);
  Assert.equal(pi.host, "filter52.example");

  let channelFilter = {
    QueryInterface: ChromeUtils.generateQI(["nsIProtocolProxyChannelFilter"]),
    applyFilter(service, channel) {
      Assert.ok(channel instanceof Ci.nsIChannel);
      return service.newProxyInfo("http", "channel52.example", 3128, 0, 10, null);
    },
  };
  pps.registerChannelFilter(channelFilter, 0);
  pi = await resolve(pps, "http://www.mozilla.org/");
  pps.unregisterChannelFilter(channelFilter);
  Assert.equal(pi.host, "channel52.example");

  // 153 filters report through a callback.
  let pps153 = pps.QueryInterface(Ci.nsIProtocolProxyService153);
  let filter153 = {
    QueryInterface: ChromeUtils.generateQI(["nsIProtocolProxyFilter153"]),
    applyFilter153(uri, proxy, callback) {
      callback.onProxyFilterResult(
        pps153.newProxyInfo153(
          "http",
          "filter153.example",
          3128,
          "",
          "",
          0,
          10,
          null
        )
      );
    },
  };
  pps153.registerFilter153(filter153, 0);
  Assert.ok(pps153.hasProxyFilterRegistered);
  pi = await resolve(pps, "http://www.mozilla.org/");
  pps153.unregisterFilter153(filter153);
  Assert.equal(pi.host, "filter153.example");
  Assert.equal(pps153.hasProxyFilterRegistered, false);
});

add_task(async function test_dashboard() {
  let dashboard = Cc["@mozilla.org/network/dashboard;1"].getService(
    Ci.nsIDashboard
  );
  Assert.ok(!("requestAltSvcCache" in dashboard));
  Assert.ok(!("requestDNSHTTPSRRLookup" in dashboard));
  Assert.ok("requestDNSLookup" in dashboard);

  let data = await new Promise(done => dashboard.requestSockets(done));
  Assert.ok(Array.isArray(data.sockets));

  let dashboard153 = dashboard.QueryInterface(Ci.nsIDashboard153);
  data = await new Promise(done => dashboard153.requestAltSvcCache(done));
  Assert.ok(data);
});

add_task(function test_network_link_service() {
  let cid = "@mozilla.org/network/network-link-service;1";
  if (!(cid in Cc)) {
    return;
  }
  let nls = Cc[cid].getService(Ci.nsINetworkLinkService);
  Assert.ok(!("networkID" in nls));
  Assert.ok(!("dnsSuffixList" in nls));
  Assert.equal(typeof nls.isLinkUp, "boolean");
  let nls153 = nls.QueryInterface(Ci.nsINetworkLinkService153);
  Assert.equal(typeof nls153.networkID, "string");
  Assert.equal(typeof nls153.platformDNSIndications, "number");
});

add_task(function test_system_proxy_settings() {
  let cid = "@mozilla.org/system-proxy-settings;1";
  if (!(cid in Cc)) {
    return;
  }
  let settings = Cc[cid].getService(Ci.nsISystemProxySettings);
  Assert.ok(!("systemWPADSetting" in settings));
  Assert.ok(!("setSystemProxyInfo" in settings));
  Assert.equal(typeof settings.mainThreadOnly, "boolean");
  let settings153 = settings.QueryInterface(Ci.nsISystemProxySettings153);
  Assert.equal(typeof settings153.systemProxyDirect, "boolean");
});
