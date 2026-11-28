/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

// nsIAudioChannelAgent and nsISuspendedTypes are declared as in Firefox 52;
// the later declarations live on nsIAudioChannelAgent153 and
// nsISuspendedTypes153.

function run_test() {
  // nsISuspendedTypes keeps its 52 IID and 52 constant values.
  Assert.equal(
    Ci.nsISuspendedTypes.number,
    "{2822a840-f009-11e5-a837-0800200c9a66}"
  );
  Assert.equal(Ci.nsISuspendedTypes.NONE_SUSPENDED, 0);
  Assert.equal(Ci.nsISuspendedTypes.SUSPENDED_PAUSE, 1);
  Assert.equal(Ci.nsISuspendedTypes.SUSPENDED_BLOCK, 2);
  Assert.equal(Ci.nsISuspendedTypes.SUSPENDED_PAUSE_DISPOSABLE, 3);
  Assert.equal(Ci.nsISuspendedTypes.SUSPENDED_STOP_DISPOSABLE, 4);

  // The later values live on the twin.
  Assert.notEqual(Ci.nsISuspendedTypes153.number, Ci.nsISuspendedTypes.number);
  Assert.equal(Ci.nsISuspendedTypes153.NONE_SUSPENDED, 0);
  Assert.equal(Ci.nsISuspendedTypes153.SUSPENDED_BLOCK, 1);
  Assert.equal(Ci.nsISuspendedTypes153.SUSPENDED_PAUSE, undefined);
  Assert.equal(Ci.nsISuspendedTypes153.SUSPENDED_PAUSE_DISPOSABLE, undefined);
  Assert.equal(Ci.nsISuspendedTypes153.SUSPENDED_STOP_DISPOSABLE, undefined);

  // Both agent interfaces are native-only (not scriptable), as in 52.
  Assert.equal(Ci.nsIAudioChannelAgent, undefined);
  Assert.equal(Ci.nsIAudioChannelAgent153, undefined);
}
