/* Any copyright is dedicated to the Public Domain.
   http://creativecommons.org/publicdomain/zero/1.0/ */

"use strict";

// nsIPushService, nsIPushSubscription, nsIPushNotifier and nsIPushData are
// declared as in Firefox 52; the later declarations live on the *153
// interfaces, which the same objects implement.

const systemPrincipal = Services.scriptSecurityManager.getSystemPrincipal();

var db;

// Wrappers created in a fresh compartment only know the interfaces they were
// reached through, so the 153 members must be absent there. System-principal
// sandboxes share one compartment (and XPConnect scope) by default, where
// PushService.sys.mjs already reached the notifier through nsIPushNotifier153.
function getService52(contractID, iface) {
  const sandbox = Cu.Sandbox(systemPrincipal, {
    wantComponents: true,
    freshCompartment: true,
  });
  return Cu.evalInSandbox(
    `Components.classes["${contractID}"]
       .getService(Components.interfaces.${iface})`,
    sandbox,
    undefined,
    "resource://gre/modules/test_nsIPushService_52.js"
  );
}

function generateKey() {
  return crypto.subtle
    .generateKey({ name: "ECDSA", namedCurve: "P-256" }, true, [
      "sign",
      "verify",
    ])
    .then(cryptoKey => crypto.subtle.exportKey("raw", cryptoKey.publicKey))
    .then(publicKey => Array.from(new Uint8Array(publicKey)));
}

function subscribeWithKey52(service, scope, key) {
  return new Promise(resolve => {
    service.subscribeWithKey(
      scope,
      systemPrincipal,
      key.length,
      key,
      (result, subscription) => resolve({ result, subscription })
    );
  });
}

function run_test() {
  do_get_profile();
  run_next_test();
}

add_task(async function setUp() {
  db = PushServiceWebSocket.newPushDB();
  registerCleanupFunction(() => {
    return db.drop().then(_ => db.close());
  });
  await setUpServiceInParent(PushService, db);
});

add_task(function test_interface_ids() {
  equal(Ci.nsIPushService.number, "{678ef584-bf25-47aa-ac84-03efc0865b68}");
  equal(
    Ci.nsIPushSubscription.number,
    "{1de32d5c-ea88-4c9e-9626-b032bd87f415}"
  );
  equal(Ci.nsIPushNotifier.number, "{b00dfdeb-14e5-425b-adc7-b531442e3216}");
  equal(Ci.nsIPushData.number, "{dfc4f151-cead-40df-8eb7-7a7a67c54b16}");
  for (const name of [
    "nsIPushService",
    "nsIPushSubscription",
    "nsIPushNotifier",
    "nsIPushData",
  ]) {
    notEqual(Ci[name + "153"].number, Ci[name].number, name);
  }
});

add_task(async function test_service_52() {
  const service = getService52("@mozilla.org/push/Service;1", "nsIPushService");
  for (const name of [
    "subscribe",
    "subscribeWithKey",
    "unsubscribe",
    "getSubscription",
    "clearForDomain",
  ]) {
    equal(typeof service[name], "function", name);
  }
  for (const name of [
    "subscribeWithKey153",
    "clearForDomain153",
    "clearForPrincipal",
  ]) {
    ok(!(name in service), name);
  }
  equal(service.pushTopic, "push-message");

  let { result, subscription } = await subscribeWithKey52(
    service,
    "https://example.com/sub-key/invalid-52",
    [0, 1]
  );
  equal(result, Cr.NS_ERROR_DOM_PUSH_INVALID_KEY_ERR);
  strictEqual(subscription, null);

  const key = await generateKey();
  ({ result, subscription } = await subscribeWithKey52(
    service,
    "https://example.com/sub-key/ok-52",
    key
  ));
  ok(Components.isSuccessCode(result), "Created a subscription with a key");

  info("Checking the 52 subscription");

  ok(subscription.endpoint.startsWith("https://example.org/push"));
  ok(subscription.isSystemSubscription);
  ok(!subscription.quotaApplies());
  ok(!("getKey153" in subscription));
  const keyLength = {};
  deepEqual(Array.from(subscription.getKey("appServer", keyLength)), key);
  equal(keyLength.value, key.length);
  deepEqual(Array.from(subscription.getKey("unknown")), []);

  const subscription153 = subscription.QueryInterface(
    Ci.nsIPushSubscription153
  );
  deepEqual(Array.from(subscription153.getKey153("appServer")), key);
  deepEqual(Array.from(subscription153.getKey153("unknown")), []);

  info("Using the 153 service");

  const service153 = service.QueryInterface(Ci.nsIPushService153);
  equal(typeof service153.subscribeWithKey153, "function");
  equal(typeof service153.clearForPrincipal, "function");

  info("Clearing every domain through the 52 service");

  result = await new Promise(resolve => service.clearForDomain("*", resolve));
  ok(Components.isSuccessCode(result), "Cleared every domain");
});

add_task(async function test_notifier_52() {
  const notifier = getService52(
    "@mozilla.org/push/Notifier;1",
    "nsIPushNotifier"
  );
  for (const name of [
    "notifyPush",
    "notifyPushWithData",
    "notifySubscriptionChange",
    "notifySubscriptionModified",
    "notifyError",
  ]) {
    equal(typeof notifier[name], "function", name);
  }
  for (const name of ["notifyPushWithData153", "notifySubscriptionChange153"]) {
    ok(!(name in notifier), name);
  }

  info("Notifying a message with data through the 52 notifier");

  const textData = '{"hello":"world"}';
  const payload = Array.from(new TextEncoder().encode(textData));
  const pushPromise = promiseObserverNotification(
    PushServiceComponent.pushTopic
  );
  notifier.notifyPushWithData(
    "chrome://notify-test-52",
    systemPrincipal,
    "" /* messageId */,
    payload.length,
    payload
  );
  const { subject, data: scope } = await pushPromise;
  equal(scope, "chrome://notify-test-52");

  const data = subject.QueryInterface(Ci.nsIPushMessage).data;
  ok(!("binary153" in data));
  equal(data.text(), textData);
  deepEqual(data.binary(), payload);
  const dataLength = {};
  deepEqual(data.binary(dataLength), payload);
  equal(dataLength.value, payload.length);
  deepEqual(data.QueryInterface(Ci.nsIPushData153).binary153(), payload);

  info("Notifying a subscription change through the 52 notifier");

  const changePromise = promiseObserverNotification(
    PushServiceComponent.subscriptionChangeTopic
  );
  notifier.notifySubscriptionChange("chrome://notify-test-52", systemPrincipal);
  equal((await changePromise).data, "chrome://notify-test-52");

  info("Using the 153 notifier");

  const notifier153 = notifier.QueryInterface(Ci.nsIPushNotifier153);
  const push153Promise = promiseObserverNotification(
    PushServiceComponent.pushTopic
  );
  notifier153.notifyPushWithData153(
    "chrome://notify-test-153",
    systemPrincipal,
    "" /* messageId */,
    payload
  );
  const data153 = (await push153Promise).subject.QueryInterface(
    Ci.nsIPushMessage
  ).data;
  deepEqual(data153.binary(), payload);
});
