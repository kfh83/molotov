/* Any copyright is dedicated to the Public Domain.
   http://creativecommons.org/publicdomain/zero/1.0/ */

// nsIDOMGeoPositionErrorCallback is declared as in Firefox 52 (taking an
// nsIDOMGeoPositionError); later versions' declaration lives on
// nsIDOMGeoPositionErrorCallback153.

add_task(function test_geo_error_callback_52() {
  Assert.equal(
    Ci.nsIDOMGeoPositionErrorCallback.number,
    "{7d9b09d9-4843-43eb-a7a7-67f7dda6b3c4}"
  );
  Assert.notEqual(
    Ci.nsIDOMGeoPositionErrorCallback153.number,
    Ci.nsIDOMGeoPositionErrorCallback.number
  );
  // 52 declared nsIDOMGeoPositionError non-scriptable, so it has no Ci entry.
  Assert.equal(Ci.nsIDOMGeoPositionError, undefined);
});
