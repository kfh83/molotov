/**
 * Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/
 */

// nsIQuotaManagerService, nsIQuotaRequestBase, nsIQuotaRequest,
// nsIQuotaUsageResult and nsIQuotaOriginUsageResult are declared as in
// Firefox 52; the later declarations live on the *153 interfaces, which the
// same objects implement.

// Wrappers created in a fresh system sandbox only know the interfaces they
// were reached through, so the 153 members must be absent there.
function getService52() {
  const sandbox = Cu.Sandbox(
    Services.scriptSecurityManager.getSystemPrincipal(),
    { wantComponents: true }
  );
  return Cu.evalInSandbox(
    `Components.classes["@mozilla.org/dom/quota-manager-service;1"]
       .getService(Components.interfaces.nsIQuotaManagerService)`,
    sandbox,
    undefined,
    "resource://gre/modules/test_nsIQuotaManagerService_52.js"
  );
}

function completed(request) {
  return new Promise(resolve => {
    request.callback = resolve;
  });
}

async function testSteps() {
  const principal = getPrincipal("http://example.com");

  info("Checking the interface ids");

  Assert.equal(
    Ci.nsIQuotaManagerService.number,
    "{1b3d0a38-8151-4cf9-89fa-4f92c2ef0e7e}"
  );
  Assert.equal(
    Ci.nsIQuotaRequestBase.number,
    "{9af54222-0407-48fd-a4ab-9457c986fc49}"
  );
  Assert.equal(
    Ci.nsIQuotaRequest.number,
    "{22890e3e-ff25-4372-9684-d901060e2f6c}"
  );
  Assert.equal(
    Ci.nsIQuotaUsageResult.number,
    "{d8c9328b-9aa8-4f5d-90e6-482de4a6d5b8}"
  );
  Assert.equal(
    Ci.nsIQuotaOriginUsageResult.number,
    "{96df03d2-116a-493f-bb0b-118c212a6b32}"
  );
  for (const name of [
    "nsIQuotaManagerService",
    "nsIQuotaRequestBase",
    "nsIQuotaRequest",
    "nsIQuotaUsageResult",
    "nsIQuotaOriginUsageResult",
  ]) {
    Assert.notEqual(Ci[name + "153"].number, Ci[name].number, name);
  }

  info("Checking the members of the 52 service");

  const qms = getService52();
  for (const name of [
    "getUsage",
    "getUsageForPrincipal",
    "clear",
    "clearStoragesForPrincipal",
    "reset",
  ]) {
    Assert.equal(typeof qms[name], "function", name);
  }
  for (const name of [
    "storageName",
    "estimate",
    "listOrigins",
    "clearStoragesForOriginPrefix",
    "getUsageForPrincipal153",
    "clear153",
    "clearStoragesForPrincipal153",
    "reset153",
  ]) {
    Assert.ok(!(name in qms), name);
  }

  info("Clearing through the 52 service");

  let request = qms.clear();
  Assert.ok("callback" in request);
  Assert.ok("resultCode" in request);
  Assert.ok(!("result" in request));
  Assert.ok(!("resultName" in request));
  await completed(request);
  Assert.equal(request.resultCode, Cr.NS_OK);
  Assert.equal(
    request.QueryInterface(Ci.nsIQuotaRequest153).resultName,
    "NS_OK"
  );

  info("Getting the origin usage through the 52 service");

  let usageRequest;
  let usageCompleted = new Promise(resolve => {
    usageRequest = qms.getUsageForPrincipal(principal, resolve);
  });
  Assert.equal(typeof usageRequest.cancel, "function");
  Assert.ok(!("resultName" in usageRequest));
  await usageCompleted;
  Assert.equal(usageRequest.resultCode, Cr.NS_OK);
  let result = usageRequest.result;
  Assert.ok(!("databaseUsage" in result));
  Assert.equal(result.usage, 0);
  Assert.equal(result.fileUsage, 0);
  Assert.equal(result.limit, 0);
  Assert.ok(result instanceof Ci.nsIQuotaOriginUsageResult);
  Assert.equal(
    result.QueryInterface(Ci.nsIQuotaOriginUsageResult153).databaseUsage,
    0
  );

  info("Getting the group usage through the 52 service");

  usageCompleted = new Promise(resolve => {
    usageRequest = qms.getUsageForPrincipal(principal, resolve, true);
  });
  await usageCompleted;
  Assert.equal(usageRequest.resultCode, Cr.NS_OK);
  result = usageRequest.result;
  Assert.ok(result.limit > 0);
  Assert.equal(result.fileUsage, 0);

  info("Clearing an origin through the 52 service");

  request = qms.clearStoragesForPrincipal(principal, null, true);
  await completed(request);
  Assert.equal(request.resultCode, Cr.NS_OK);

  Assert.throws(
    () =>
      qms.clearStoragesForPrincipal(
        getPrincipal("http://example.com", { userContextId: 1 }),
        null,
        true
      ),
    /NS_ERROR_ILLEGAL_VALUE/
  );

  request = qms.clearStoragesForPrincipal(principal, "default");
  await completed(request);
  Assert.equal(request.resultCode, Cr.NS_OK);

  info("Getting the usage of all origins through the 52 service");

  usageCompleted = new Promise(resolve => {
    usageRequest = qms.getUsage(resolve);
  });
  await usageCompleted;
  Assert.equal(usageRequest.resultCode, Cr.NS_OK);
  Assert.ok(Array.isArray(usageRequest.result));

  info("Resetting through the 52 service");

  request = qms.reset();
  await completed(request);
  Assert.equal(request.resultCode, Cr.NS_OK);

  info("Using the 153 service");

  const qms153 = qms.QueryInterface(Ci.nsIQuotaManagerService153);
  Assert.equal(typeof qms153.storageName, "function");
  Assert.equal(typeof qms153.clear153, "function");

  request = qms153.clear153();
  await completed(request);
  Assert.equal(request.resultCode, Cr.NS_OK);
  Assert.equal(request.resultName, "NS_OK");

  request = qms153.storageName();
  await completed(request);
  Assert.equal(request.resultCode, Cr.NS_OK);
  Assert.equal(typeof request.result, "string");

  usageCompleted = new Promise(resolve => {
    usageRequest = qms153.getUsageForPrincipal153(principal, resolve);
  });
  await usageCompleted;
  Assert.equal(usageRequest.resultCode, Cr.NS_OK);
  result = usageRequest.result;
  Assert.ok(result instanceof Ci.nsIQuotaOriginUsageResult153);
  Assert.equal(result.databaseUsage, 0);

  request = qms153.reset153();
  await completed(request);
  Assert.equal(request.resultCode, Cr.NS_OK);
}
