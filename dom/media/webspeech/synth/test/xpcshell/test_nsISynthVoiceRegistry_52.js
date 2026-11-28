/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

"use strict";

// nsISynthVoiceRegistry, nsISpeechService and nsISpeechTask are declared as
// in Firefox 52; the later declarations are nsISynthVoiceRegistry153,
// nsISpeechService153 and nsISpeechTask153.

add_task(function test_iids_and_constants() {
  Assert.equal(
    Ci.nsISynthVoiceRegistry.number,
    "{5d7a0b38-77e5-4ee5-897c-ce5db9b85d44}"
  );
  Assert.equal(
    Ci.nsISpeechService.number,
    "{9b7d59db-88ff-43d0-b6ee-9f63d042d08f}"
  );
  Assert.equal(
    Ci.nsISpeechTask.number,
    "{ad59949c-2437-4b35-8eeb-d760caab75c5}"
  );

  for (let name of [
    "nsISynthVoiceRegistry",
    "nsISpeechService",
    "nsISpeechTask",
  ]) {
    Assert.ok(Ci[name + "153"], `${name}153 exists`);
    Assert.notEqual(Ci[name + "153"].number, Ci[name].number);
  }

  // 52-only constants.
  Assert.equal(Ci.nsISpeechService.SERVICETYPE_DIRECT_AUDIO, 1);
  Assert.equal(Ci.nsISpeechService.SERVICETYPE_INDIRECT_AUDIO, 2);
  Assert.equal(Ci.nsISpeechService153.SERVICETYPE_DIRECT_AUDIO, undefined);
  Assert.equal(Ci.nsISpeechService153.SERVICETYPE_INDIRECT_AUDIO, undefined);
});

add_task(function test_registry() {
  // Keep platform voices out of the registry.
  Services.prefs.setBoolPref("media.webspeech.synth.test", true);

  let registry = Cc["@mozilla.org/synth-voice-registry;1"].getService(
    Ci.nsISynthVoiceRegistry
  );

  // A fresh 52 wrapper lacks the later members.
  Assert.ok(!("notifyVoicesError" in registry));
  Assert.ok(!("addVoice153" in registry));
  Assert.ok(!("removeVoice153" in registry));
  Assert.equal(typeof registry.addVoice, "function");
  Assert.equal(typeof registry.removeVoice, "function");

  // A service that only implements the 52 interface.
  let service52 = {
    QueryInterface: ChromeUtils.generateQI(["nsISpeechService"]),
    serviceType: Ci.nsISpeechService.SERVICETYPE_INDIRECT_AUDIO,
    speak() {},
  };
  let other52 = {
    QueryInterface: ChromeUtils.generateQI(["nsISpeechService"]),
    serviceType: Ci.nsISpeechService.SERVICETYPE_INDIRECT_AUDIO,
    speak() {},
  };

  const uri52 = "urn:moz-tts:test52:voice";
  registry.addVoice(service52, uri52, "Voice 52", "x-test-52", true, false);
  Assert.equal(registry.getVoiceName(uri52), "Voice 52");
  Assert.equal(registry.getVoiceLang(uri52), "x-test-52");
  Assert.ok(registry.isLocalVoice(uri52));
  Assert.ok(!registry.isDefaultVoice(uri52));

  // Only the service that added the voice may remove it.
  Assert.throws(
    () => registry.removeVoice(other52, uri52),
    /NS_ERROR_ILLEGAL_VALUE/
  );
  registry.removeVoice(service52, uri52);
  Assert.throws(
    () => registry.getVoiceName(uri52),
    /NS_ERROR_NOT_AVAILABLE/
  );

  // The same object answers the later interface.
  let registry153 = registry.QueryInterface(Ci.nsISynthVoiceRegistry153);
  Assert.equal(typeof registry153.notifyVoicesError, "function");
  Assert.equal(typeof registry153.addVoice153, "function");
  Assert.equal(typeof registry153.removeVoice153, "function");

  let service153 = {
    QueryInterface: ChromeUtils.generateQI(["nsISpeechService153"]),
    speak153() {},
  };
  const uri153 = "urn:moz-tts:test153:voice";
  registry153.addVoice153(
    service153,
    uri153,
    "Voice 153",
    "x-test-153",
    false,
    false
  );
  Assert.equal(registry153.getVoiceName(uri153), "Voice 153");
  Assert.ok(!registry153.isLocalVoice(uri153));
  registry153.removeVoice153(service153, uri153);
  Assert.throws(
    () => registry153.getVoiceLang(uri153),
    /NS_ERROR_NOT_AVAILABLE/
  );
});
