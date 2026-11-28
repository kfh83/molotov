/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

// nsIPowerManagerService is declared as in Firefox 52; the later declaration
// lives on nsIPowerManagerService153, which the same service implements.

const TOPIC = "test-nsIPowerManagerService-52";

function run_test() {
  Assert.equal(
    Ci.nsIPowerManagerService.number,
    "{ba7ca4c1-9d92-4425-a83b-85dd7fa953f7}"
  );
  Assert.notEqual(
    Ci.nsIPowerManagerService153.number,
    Ci.nsIPowerManagerService.number
  );

  const pm = Cc["@mozilla.org/power/powermanagerservice;1"].getService(
    Ci.nsIPowerManagerService
  );
  Assert.ok("powerOff" in pm);
  Assert.ok("reboot" in pm);
  Assert.ok("restart" in pm);
  Assert.ok("newWakeLock" in pm);
  Assert.ok(!("newWakeLock153" in pm));

  // The Gonk power backend is gone.
  Assert.throws(() => pm.powerOff(), /NS_ERROR_NOT_IMPLEMENTED/);
  Assert.throws(() => pm.reboot(), /NS_ERROR_NOT_IMPLEMENTED/);
  Assert.throws(() => pm.restart(), /NS_ERROR_NOT_IMPLEMENTED/);

  // 52 newWakeLock returns the lock as nsISupports.
  Assert.equal(pm.getWakeLockState(TOPIC), "unlocked");
  const lock = pm.newWakeLock(TOPIC);
  Assert.ok(lock);
  Assert.equal(pm.getWakeLockState(TOPIC), "locked-background");
  lock.QueryInterface(Ci.nsIWakeLock).unlock();
  Assert.equal(pm.getWakeLockState(TOPIC), "unlocked");

  // 153 shape through the twin.
  const pm153 = pm.QueryInterface(Ci.nsIPowerManagerService153);
  const lock153 = pm153.newWakeLock153(TOPIC);
  Assert.ok(lock153 instanceof Ci.nsIWakeLock);
  Assert.equal(pm153.getWakeLockState(TOPIC), "locked-background");
  lock153.unlock();
  Assert.equal(pm153.getWakeLockState(TOPIC), "unlocked");
}
