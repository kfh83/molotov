/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

// nsIMediaManagerService and nsIMediaDevice are declared as in Firefox 52;
// the later declarations live on nsIMediaManagerService153 and
// nsIMediaDevice153, which the same objects implement.

function run_test() {
  Assert.equal(
    Ci.nsIMediaManagerService.number,
    "{24b23e01-33fd-401f-ba25-6e52658750b0}"
  );
  Assert.notEqual(
    Ci.nsIMediaManagerService153.number,
    Ci.nsIMediaManagerService.number
  );
  Assert.equal(
    Ci.nsIMediaDevice.number,
    "{ba3b2e08-1c07-4cd3-8822-f4d7e35ff2ae}"
  );
  Assert.notEqual(Ci.nsIMediaDevice153.number, Ci.nsIMediaDevice.number);

  // The capture state constants are 153 additions.
  Assert.equal(Ci.nsIMediaManagerService.STATE_NOCAPTURE, undefined);
  Assert.equal(Ci.nsIMediaManagerService.STATE_CAPTURE_ENABLED, undefined);
  Assert.equal(Ci.nsIMediaManagerService.STATE_CAPTURE_DISABLED, undefined);

  const mm = Cc["@mozilla.org/mediaManagerService;1"].getService(
    Ci.nsIMediaManagerService
  );
  Assert.ok("mediaCaptureWindowState" in mm);
  Assert.ok(!("mediaCaptureWindowState153" in mm));
  Assert.ok(!("STATE_NOCAPTURE" in mm));
  Assert.ok("sanitizeDeviceIds" in mm);
  Assert.equal(mm.activeMediaCaptureWindows.length, 0);

  // 52 shape: boolean outs, the last four optional.
  const video = {};
  const audio = {};
  const screen = {};
  const windowShare = {};
  const app = {};
  const browser = {};
  mm.mediaCaptureWindowState(
    null,
    video,
    audio,
    screen,
    windowShare,
    app,
    browser
  );
  for (const out of [video, audio, screen, windowShare, app, browser]) {
    Assert.strictEqual(out.value, false);
  }
  const video2 = {};
  const audio2 = {};
  mm.mediaCaptureWindowState(null, video2, audio2);
  Assert.strictEqual(video2.value, false);
  Assert.strictEqual(audio2.value, false);

  // 153 shape through the twin.
  const mm153 = mm.QueryInterface(Ci.nsIMediaManagerService153);
  Assert.equal(mm153.STATE_NOCAPTURE, 0);
  Assert.equal(mm153.STATE_CAPTURE_ENABLED, 1);
  Assert.equal(mm153.STATE_CAPTURE_DISABLED, 2);
  const camera = {};
  const microphone = {};
  const screen153 = {};
  const window153 = {};
  const browser153 = {};
  const devices = {};
  mm153.mediaCaptureWindowState153(
    null,
    camera,
    microphone,
    screen153,
    window153,
    browser153,
    devices
  );
  for (const out of [camera, microphone, screen153, window153, browser153]) {
    Assert.equal(out.value, Ci.nsIMediaManagerService153.STATE_NOCAPTURE);
  }
  Assert.deepEqual(devices.value, []);
  Assert.equal(mm153.activeMediaCaptureWindows.length, 0);
}
