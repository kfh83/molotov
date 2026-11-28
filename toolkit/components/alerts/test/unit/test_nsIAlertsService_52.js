// nsIAlertNotification, nsIAlertsService and nsIAlertsDoNotDisturb are
// declared as in Firefox 52; later declarations live on the 153 twins, which
// the same objects implement.

const PNG_1x1 =
  "data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAYAAAAfFcSJAAAADUlEQVR42mNk+M9QDwADhgGAWjR9awAAAABJRU5ErkJggg==";

add_setup(function () {
  do_get_profile();
  Services.prefs.setBoolPref("alerts.useSystemBackend", false);
  registerCleanupFunction(() => {
    Services.prefs.clearUserPref("alerts.useSystemBackend");
  });
});

add_task(function test_iids() {
  Assert.equal(
    Ci.nsIAlertNotification.number,
    "{cf2e4cb6-4b8f-4eca-aea9-d51a8f9f7a50}"
  );
  Assert.equal(
    Ci.nsIAlertsService.number,
    "{f7a36392-d98b-4141-a7d7-4e46642684e3}"
  );
  Assert.equal(
    Ci.nsIAlertsDoNotDisturb.number,
    "{c5d63e3a-259d-45a8-b964-8377967cb4d2}"
  );
  Assert.equal(
    Ci.nsIAlertNotificationImageListener.number,
    "{a71a637d-de1d-47c6-a8d2-c60b2596f471}"
  );
  Assert.notEqual(
    Ci.nsIAlertNotification153.number,
    Ci.nsIAlertNotification.number
  );
  Assert.notEqual(Ci.nsIAlertsService153.number, Ci.nsIAlertsService.number);
  Assert.notEqual(
    Ci.nsIAlertsDoNotDisturb153.number,
    Ci.nsIAlertsDoNotDisturb.number
  );
});

add_task(function test_alertsService() {
  // A fresh wrapper of the service, reached through the 52 interface only.
  const svc = Cc["@mozilla.org/alerts-service;1"].getService(
    Ci.nsIAlertsService
  );
  Assert.equal(typeof svc.showAlertNotification, "function");
  Assert.equal(typeof svc.showPersistentNotification, "function");
  Assert.equal(typeof svc.closeAlert, "function");
  Assert.ok(!("closeAlert153" in svc));
  Assert.ok(!("getHistory" in svc));
  Assert.ok(!("teardown" in svc));
  Assert.ok(!("isFullscreen" in svc));

  // The 52 closeAlert takes a principal.
  svc.closeAlert("test_nsIAlertsService_52", null);

  const svc153 = svc.QueryInterface(Ci.nsIAlertsService153);
  Assert.equal(typeof svc153.closeAlert153, "function");
  Assert.equal(typeof svc153.getHistory, "function");
  svc153.closeAlert153("test_nsIAlertsService_52", false);

  const dnd = svc.QueryInterface(Ci.nsIAlertsDoNotDisturb);
  Assert.ok(!("suppressForScreenSharing" in dnd));
  const dnd153 = svc.QueryInterface(Ci.nsIAlertsDoNotDisturb153);
  Assert.ok("suppressForScreenSharing" in dnd153);
});

add_task(function test_showAlertNotification() {
  const svc = Cc["@mozilla.org/alerts-service;1"].getService(
    Ci.nsIAlertsService
  );
  const dnd = svc.QueryInterface(Ci.nsIAlertsDoNotDisturb);
  // With do-not-disturb set, the XUL backend finishes the alert at once
  // instead of opening a window.
  dnd.manualDoNotDisturb = true;
  Assert.ok(dnd.manualDoNotDisturb);

  const topics = [];
  svc.showAlertNotification(
    "",
    "title",
    "text",
    false,
    "cookie52",
    {
      observe(subject, topic, data) {
        topics.push([topic, data]);
      },
    },
    "test_nsIAlertsService_52"
  );
  Assert.deepEqual(topics, [["alertfinished", "cookie52"]]);

  dnd.manualDoNotDisturb = false;
  Assert.ok(!dnd.manualDoNotDisturb);
});

add_task(function test_alertNotification() {
  const alert = Cc["@mozilla.org/alert-notification;1"].createInstance(
    Ci.nsIAlertNotification
  );
  Assert.equal(typeof alert.loadImage, "function");
  // The class info lists both twins, so the 153 members are visible too,
  // with the later init renamed.
  Assert.equal(typeof alert.init153, "function");

  const principal = Services.scriptSecurityManager.getSystemPrincipal();
  alert.init(
    "name52",
    "",
    "title52",
    "text52",
    true,
    "cookie52",
    "ltr",
    "en",
    "",
    principal,
    false,
    true
  );
  Assert.equal(alert.name, "name52");
  Assert.equal(alert.title, "title52");
  Assert.equal(alert.text, "text52");
  Assert.ok(alert.textClickable);
  Assert.equal(alert.cookie, "cookie52");
  Assert.equal(alert.dir, "ltr");
  Assert.equal(alert.lang, "en");
  Assert.ok(alert.requireInteraction);
  Assert.ok(!alert.actionable);
  Assert.ok(alert.principal.equals(principal));

  const alert153 = alert.QueryInterface(Ci.nsIAlertNotification153);
  Assert.ok(alert153.id.length);
  Assert.ok(!alert153.silent);
});

add_task(async function test_loadImage() {
  const missing = Cc["@mozilla.org/alert-notification;1"].createInstance(
    Ci.nsIAlertNotification
  );
  missing.init("noImage");
  let missingCalls = 0;
  missing.loadImage(0, {
    onImageReady() {
      Assert.ok(false, "An alert without imageURL has no image");
    },
    onImageMissing(aUserData) {
      Assert.equal(aUserData, null);
      missingCalls++;
    },
  });
  Assert.equal(missingCalls, 1);

  const alert = Cc["@mozilla.org/alert-notification;1"].createInstance(
    Ci.nsIAlertNotification
  );
  alert.init("withImage", PNG_1x1);
  const request = await new Promise((resolve, reject) => {
    alert.loadImage(5000, {
      onImageReady(aUserData, aRequest) {
        resolve(aRequest);
      },
      onImageMissing() {
        reject(new Error("The data: image should load"));
      },
    });
  });
  Assert.ok(request instanceof Ci.imgIRequest);
});
