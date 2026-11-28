/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

// mozIMozIntl is declared as in Firefox 52; the later declaration lives on
// mozIMozIntl153. The JS service implements both.

function run_test() {
  Assert.equal(Ci.mozIMozIntl.number, "{9f9bc42e-54f4-11e6-9aed-4b1429ac0ba0}");
  Assert.notEqual(Ci.mozIMozIntl153.number, Ci.mozIMozIntl.number);

  const mozIntl = Cc["@mozilla.org/mozintl;1"].getService(Ci.mozIMozIntl);
  Assert.equal(typeof mozIntl.addGetCalendarInfo, "function");

  // 52 shape: adds getCalendarInfo to the given object.
  const target = {};
  mozIntl.addGetCalendarInfo(target);
  Assert.equal(typeof target.getCalendarInfo, "function");
  const info = target.getCalendarInfo("en-US");
  Assert.equal(typeof info.firstDayOfWeek, "number");

  const mozIntl153 = mozIntl.QueryInterface(Ci.mozIMozIntl153);
  Assert.equal(
    mozIntl153.getCalendarInfo("en-US").firstDayOfWeek,
    info.firstDayOfWeek
  );
  Assert.ok(Services.intl.QueryInterface(Ci.mozIMozIntl));
}
