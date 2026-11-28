// nsIDNSService, nsPIDNSService, nsIDNSListener and nsIDNSRecord are declared
// as in Firefox 52. nsIDNSService153 keeps the later service declaration (its
// asyncResolve, cancelAsyncResolve and resolve are asyncResolve153,
// cancelAsyncResolve153 and resolve153 in script); nsIDNSRecord153 is the later,
// empty record base. Every record passed to a listener is a 52 nsIDNSRecord;
// nsIDNSAddrRecord derives from it.

"use strict";

function freshWrapperHas(names) {
  const sb = Cu.Sandbox(Services.scriptSecurityManager.getSystemPrincipal(), {
    freshCompartment: true,
  });
  sb.names = names;
  return Cu.evalInSandbox(
    `const dns = Components.classes["@mozilla.org/network/dns-service;1"]
       .getService(Components.interfaces.nsIDNSService);
     names.map(n => n in dns);`,
    sb,
    undefined,
    "resource://gre/modules/test_nsIDNSService_52.js"
  );
}

function lookup52(host, extended) {
  return new Promise(resolve => {
    // nsIDNSListener is [function] again.
    const listener = (request, record, status) =>
      resolve({ request, record, status });
    if (extended) {
      Services.dns.asyncResolveExtended(
        host,
        0,
        "",
        listener,
        Services.tm.currentThread
      );
    } else {
      Services.dns.asyncResolve(host, 0, listener, Services.tm.currentThread);
    }
  });
}

add_task(function test_iids_and_constants() {
  Assert.equal(
    Ci.nsIDNSService.number,
    "{de5642c6-61fc-4fcf-9a47-03226b0d4e21}"
  );
  Assert.equal(
    Ci.nsPIDNSService.number,
    "{24e598fd-7b1a-436c-9154-14d8b38df8a5}"
  );
  Assert.equal(
    Ci.nsIDNSListener.number,
    "{27d49bfe-280c-49e0-bbaa-f6200c232c3d}"
  );
  Assert.equal(
    Ci.nsIDNSRecord.number,
    "{f92228ae-c417-4188-a604-0830a95e7eb9}"
  );
  Assert.notEqual(Ci.nsIDNSService153.number, Ci.nsIDNSService.number);
  Assert.notEqual(Ci.nsIDNSRecord153.number, Ci.nsIDNSRecord.number);

  const flags52 = {
    RESOLVE_BYPASS_CACHE: 1,
    RESOLVE_CANONICAL_NAME: 2,
    RESOLVE_PRIORITY_MEDIUM: 4,
    RESOLVE_PRIORITY_LOW: 8,
    RESOLVE_SPECULATE: 16,
    RESOLVE_DISABLE_IPV6: 32,
    RESOLVE_OFFLINE: 64,
    RESOLVE_DISABLE_IPV4: 128,
    RESOLVE_ALLOW_NAME_COLLISION: 256,
  };
  for (const [name, value] of Object.entries(flags52)) {
    Assert.equal(Ci.nsIDNSService[name], value, name);
    Assert.equal(Ci.nsIDNSService153[name], value, name);
  }
  for (const name of [
    "RESOLVE_TYPE_DEFAULT",
    "RESOLVE_DISABLE_TRR",
    "MODE_TRRFIRST",
    "CONFIRM_OK",
  ]) {
    Assert.ok(!(name in Ci.nsIDNSService), name);
    Assert.ok(name in Ci.nsIDNSService153, name);
  }
});

add_task(function test_fresh_52_wrapper() {
  const present52 = [
    "asyncResolve",
    "cancelAsyncResolve",
    "resolve",
    "asyncResolveExtended",
    "cancelAsyncResolveExtended",
    "myHostName",
  ];
  const absent = [
    "asyncResolve153",
    "cancelAsyncResolve153",
    "resolve153",
    "newAdditionalInfo",
    "clearCache",
    "currentTrrMode",
    "init",
  ];
  Assert.deepEqual(
    freshWrapperHas(present52.concat(absent)),
    present52.map(() => true).concat(absent.map(() => false))
  );

  Assert.ok(Services.dns instanceof Ci.nsIDNSService153);
  Assert.ok(Services.dns instanceof Ci.nsPIDNSService);
  Assert.equal(typeof Services.dns.myHostName, "string");
});

add_task(async function test_52_async_resolve() {
  for (const extended of [false, true]) {
    const { request, record, status } = await lookup52("127.0.0.1", extended);
    Assert.equal(status, Cr.NS_OK);
    Assert.ok(request instanceof Ci.nsICancelable);
    // The 52 record carries the address members itself.
    Assert.ok(record.hasMore());
    Assert.equal(record.getNextAddrAsString(), "127.0.0.1");
    Assert.ok(!record.hasMore());
    record.rewind();
    Assert.equal(record.getScriptableNextAddr(80).address, "127.0.0.1");
    Assert.ok(record instanceof Ci.nsIDNSRecord153);
    Assert.ok(record instanceof Ci.nsIDNSAddrRecord);
    Assert.equal(typeof record.ttl, "number");
  }

  // Cancelling a lookup that is no longer pending is harmless.
  Services.dns.cancelAsyncResolve(
    "127.0.0.1",
    0,
    () => {},
    Cr.NS_ERROR_ABORT
  );
});

add_task(function test_52_sync_resolve() {
  // 52 allowed synchronous resolution on the main thread.
  const record = Services.dns.resolve("127.0.0.1", 0);
  Assert.ok(record instanceof Ci.nsIDNSRecord);
  Assert.equal(record.getNextAddrAsString(), "127.0.0.1");

  Assert.throws(
    () => Services.dns.resolve153("127.0.0.1", 0),
    /NS_ERROR_NOT_AVAILABLE/
  );
});

add_task(async function test_153_async_resolve() {
  const record = await new Promise((resolve, reject) => {
    Services.dns.asyncResolve153(
      "127.0.0.1",
      Ci.nsIDNSService153.RESOLVE_TYPE_DEFAULT,
      Ci.nsIDNSService153.RESOLVE_DEFAULT_FLAGS,
      null,
      {
        QueryInterface: ChromeUtils.generateQI(["nsIDNSListener"]),
        onLookupComplete(request, rec, status) {
          if (Components.isSuccessCode(status)) {
            resolve(rec);
          } else {
            reject(status);
          }
        },
      },
      Services.tm.currentThread,
      {}
    );
  });
  const addr = record.QueryInterface(Ci.nsIDNSAddrRecord);
  Assert.equal(addr.getNextAddrAsString(), "127.0.0.1");
  Assert.equal(typeof addr.IsTRR(), "boolean");
});
