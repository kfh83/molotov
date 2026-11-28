/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

// nsIProfiler is declared as in Firefox 52; later additions live on
// nsIProfiler153, which the same service implements.

add_task(async function test_nsIProfiler_52() {
  Assert.equal(Ci.nsIProfiler.number, "{ead3f75c-0e0e-4fbb-901c-1e5392ef5b2a}");
  Assert.notEqual(Ci.nsIProfiler153.number, Ci.nsIProfiler.number);
  Assert.notEqual(
    Ci.nsIProfilerStartParams153.number,
    "{0a175ba7-8fcf-4ce9-9c4b-ccc6272f4425}"
  );

  const profiler = Cc["@mozilla.org/tools/profiler;1"].getService(
    Ci.nsIProfiler
  );
  for (const name of [
    "CanProfile",
    "AddMarker",
    "getSharedLibraryInformation",
    "profileGatherer",
    "StartProfiler",
    "StartProfiler153",
    "GetFeatures153",
  ]) {
    Assert.ok(name in profiler, name);
  }

  Assert.ok(profiler.CanProfile());
  const features = profiler.GetFeatures({});
  Assert.ok(Array.isArray(features));
  Assert.ok(features.includes("js"));
  Assert.deepEqual(features, profiler.GetFeatures153());
  Assert.ok(Array.isArray(JSON.parse(profiler.getSharedLibraryInformation())));

  profiler.StartProfiler(1000, 10, ["js"], 1);
  Assert.ok(profiler.IsActive());
  Assert.equal(profiler.profileGatherer, null);
  profiler.AddMarker("test_nsIProfiler_52");
  profiler.PauseSampling();
  Assert.ok(profiler.IsPaused());
  profiler.ResumeSampling();
  Assert.ok(!profiler.IsPaused());
  const profile = await profiler.getProfileDataAsync();
  Assert.equal(typeof profile.meta, "object");
  profiler.StopProfiler();
  Assert.ok(!profiler.IsActive());

  const profiler153 = profiler.QueryInterface(Ci.nsIProfiler153);
  await profiler153.StartProfiler153(1000, 10, ["js"]);
  Assert.ok(profiler153.IsActive());
  await profiler153.StopProfiler153();
  Assert.ok(!profiler153.IsActive());
});
