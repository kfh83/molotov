/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

// Firefox 52's nsIScreen, nsIScreenManager, nsIAppShell, nsISound and
// nsIFontEnumerator beside their 153 twins.

add_task(function test_iids() {
  Assert.equal(Ci.nsIScreen.number, "{826e80c8-d70f-42e2-8aa9-82c05f2a370a}");
  Assert.equal(
    Ci.nsIScreenManager.number,
    "{e8a96e60-6b61-4a14-bacc-53891604b502}"
  );
  Assert.equal(Ci.nsISound.number, "{c3c28d92-a17f-43df-976d-4eeae6f995fc}");
  Assert.equal(
    Ci.nsIFontEnumerator.number,
    "{924d98d9-3518-4cb4-8708-c74fe8e3ec3c}"
  );
  for (let name of [
    "nsIScreen",
    "nsIScreenManager",
    "nsISound",
    "nsIFontEnumerator",
  ]) {
    Assert.ok(Ci[name + "153"], `${name}153 exists`);
    Assert.notEqual(Ci[name + "153"].number, Ci[name].number);
  }
  // Neither declaration of nsIAppShell is scriptable, as in 52.
  Assert.ok(!("nsIAppShell" in Ci));
  Assert.ok(!("nsIAppShell153" in Ci));
});

add_task(function test_screen_constants() {
  Assert.equal(Ci.nsIScreen.BRIGHTNESS_DIM, 0);
  Assert.equal(Ci.nsIScreen.BRIGHTNESS_FULL, 1);
  Assert.equal(Ci.nsIScreen.BRIGHTNESS_LEVELS, 2);
  Assert.equal(Ci.nsIScreen.ROTATION_0_DEG, 0);
  Assert.equal(Ci.nsIScreen.ROTATION_90_DEG, 1);
  Assert.equal(Ci.nsIScreen.ROTATION_180_DEG, 2);
  Assert.equal(Ci.nsIScreen.ROTATION_270_DEG, 3);
  Assert.equal(Ci.nsIScreen153.ROTATION_0_DEG, undefined);
});

add_task(function test_screen_manager() {
  // The manager and its screens have class info listing both twins.
  let sm = Cc["@mozilla.org/gfx/screenmanager;1"].getService(
    Ci.nsIScreenManager
  );
  for (let m of [
    "screenForRect",
    "screenForId",
    "primaryScreen",
    "numberOfScreens",
    "systemDefaultScale",
    "totalScreenPixels",
  ]) {
    Assert.ok(m in sm, `member ${m}`);
  }
  Assert.ok(!("screenForNativeWidget" in sm), "noscript as in 52");
  Assert.equal(typeof sm.numberOfScreens, "number");
  Assert.ok(sm.systemDefaultScale > 0);
  Assert.ok(sm instanceof Ci.nsIScreenManager153);

  let screen = sm.primaryScreen;
  Assert.ok(screen instanceof Ci.nsIScreen);
  for (let m of [
    "id",
    "lockMinimumBrightness",
    "unlockMinimumBrightness",
    "rotation",
    "GetRect",
    "GetAvailRectDisplayPix",
    "contentsScaleFactor",
    "dpi",
  ]) {
    Assert.ok(m in screen, `member ${m}`);
  }
  Assert.equal(typeof screen.id, "number");
  Assert.ok(screen.id > 0);
  Assert.equal(screen.rotation, Ci.nsIScreen.ROTATION_0_DEG);
  Assert.throws(() => {
    screen.rotation = Ci.nsIScreen.ROTATION_90_DEG;
  }, /NS_ERROR_NOT_AVAILABLE/);
  screen.lockMinimumBrightness(Ci.nsIScreen.BRIGHTNESS_FULL);
  screen.unlockMinimumBrightness(Ci.nsIScreen.BRIGHTNESS_FULL);

  let width = {};
  let height = {};
  screen.GetRect({}, {}, width, height);
  Assert.equal(typeof width.value, "number");
  Assert.equal(typeof height.value, "number");

  let rectScreen = sm.screenForRect(0, 0, 1, 1);
  Assert.equal(typeof rectScreen.id, "number");

  if (sm.numberOfScreens > 0) {
    Assert.equal(sm.screenForId(screen.id).id, screen.id);
  }
  Assert.throws(() => sm.screenForId(0xffffffff), /NS_ERROR_FAILURE/);

  let screen153 = screen.QueryInterface(Ci.nsIScreen153);
  Assert.equal(typeof screen153.dpi, "number");
  Assert.equal(typeof screen153.isPseudoDisplay, "boolean");
  let sm153 = sm.QueryInterface(Ci.nsIScreenManager153);
  Assert.equal(typeof sm153.totalScreenPixels, "number");
});

add_task(function test_sound() {
  if (!("@mozilla.org/sound;1" in Cc)) {
    return;
  }
  let sound = Cc["@mozilla.org/sound;1"].getService(Ci.nsISound);
  Assert.ok("play" in sound);
  Assert.ok("playSystemSound" in sound);
  Assert.equal(sound.EVENT_EDITOR_MAX_LEN, 7);
  // An empty alias and an obsolete alias without a system sound are silent.
  sound.playSystemSound("");
  sound.playSystemSound("_moz_selectdialog");

  let sound153 = sound.QueryInterface(Ci.nsISound153);
  Assert.ok("playEventSound" in sound153);
  Assert.equal(Ci.nsISound153.EVENT_EDITOR_MAX_LEN, 7);
});

add_task(function test_font_enumerator() {
  let fe = Cc["@mozilla.org/gfx/fontenumerator;1"].createInstance(
    Ci.nsIFontEnumerator
  );
  for (let m of [
    "EnumerateAllFonts",
    "EnumerateFonts",
    "updateFontList",
    "EnumerateAllFonts153",
    "EnumerateFonts153",
    "EnumerateAllFontsAsync",
  ]) {
    Assert.ok(m in fe, `member ${m}`);
  }

  // 52 calls pass an out object for the count.
  let count = {};
  let all = fe.EnumerateAllFonts(count);
  Assert.ok(Array.isArray(all));
  Assert.equal(count.value, all.length);
  Assert.ok(Array.isArray(fe.EnumerateFonts("x-western", "serif", {})));
  Assert.throws(() => fe.EnumerateAllFonts(), /Not enough arguments/);
  Assert.equal(fe.updateFontList(), false);

  let fe153 = fe.QueryInterface(Ci.nsIFontEnumerator153);
  Assert.deepEqual(fe153.EnumerateAllFonts153(), all);
});
