/* Any copyright is dedicated to the Public Domain.
   http://creativecommons.org/publicdomain/zero/1.0/ */

/*
 * nsIToolkitProfileService, nsIToolkitProfile, nsIProfileMigrator and
 * nsINativeAppSupport are declared as in Firefox 52; the later declarations
 * are the *153 interfaces. The profile service and its profiles implement both.
 */

add_task(async () => {
  Assert.equal(
    Ci.nsIToolkitProfileService.number,
    "{1947899b-f369-48fa-89da-f7c37bb1e6bc}"
  );
  Assert.equal(
    Ci.nsIToolkitProfile.number,
    "{7422b090-4a86-4407-972e-75468a625388}"
  );
  Assert.equal(
    Ci.nsIProfileMigrator.number,
    "{3df284a5-2258-4d46-a664-761ecdc04c22}"
  );
  Assert.equal(
    Ci.nsINativeAppSupport.number,
    "{5fdf8480-1f98-11d4-8077-00600811a9c3}"
  );
  for (let name of [
    "nsIToolkitProfileService153",
    "nsIToolkitProfile153",
    "nsIProfileMigrator153",
    "nsINativeAppSupport153",
  ]) {
    Assert.ok(name in Ci, `${name} exists`);
  }

  // 153-only constants live on the later declaration only.
  Assert.equal(Ci.nsIToolkitProfileService.launchWithProfile, undefined);
  Assert.equal(Ci.nsIToolkitProfileService153.launchWithProfile, 1);

  selectStartupProfile();

  let service = Cc["@mozilla.org/toolkit/profile-service;1"].getService(
    Ci.nsIToolkitProfileService
  );
  Assert.ok(service instanceof Ci.nsIToolkitProfileService153);

  // 52 createProfile takes no telemetry source.
  let profile = service.createProfile(null, "profile52");
  Assert.ok(profile instanceof Ci.nsIToolkitProfile);
  Assert.ok(profile instanceof Ci.nsIToolkitProfile153);
  Assert.equal(profile.name, "profile52");
  Assert.ok(profile.rootDir.exists());
  Assert.equal(service.getProfileByName("profile52"), profile);

  // 52 selectedProfile follows the default profile.
  service.selectedProfile = profile;
  Assert.equal(service.selectedProfile, profile);
  Assert.equal(service.defaultProfile, profile);

  Assert.equal(service.startOffline, false);
  service.startOffline = true;
  Assert.equal(service.startOffline, true);

  let lockDir = makeRandomProfileDir("locked52");
  let lock = service.lockProfilePath(lockDir, lockDir);
  Assert.ok(lock.directory.equals(lockDir));
  lock.unlock();

  Assert.throws(
    () => service.createDefaultProfileForApp("p", "app", "vendor"),
    /NS_ERROR_NOT_IMPLEMENTED/
  );

  profile.remove(true);
});
