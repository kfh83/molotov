/* Any copyright is dedicated to the Public Domain.
   http://creativecommons.org/publicdomain/zero/1.0/ */

// mozIPlacesAutoComplete is declared as in Firefox 52 (constants plus
// registerOpenPage/unregisterOpenPage); the later declaration, with the
// cenums the Places SQL functions use, is mozIPlacesAutoComplete153.

add_task(function test_iids() {
  Assert.equal(
    Ci.mozIPlacesAutoComplete.number,
    "{61b6348a-09e1-4810-8057-f8cb3cec6ef8}"
  );
  Assert.notEqual(
    Ci.mozIPlacesAutoComplete153.number,
    Ci.mozIPlacesAutoComplete.number
  );
});

add_task(function test_52_constants() {
  let ac = Ci.mozIPlacesAutoComplete;
  Assert.equal(ac.MATCH_ANYWHERE, 0);
  Assert.equal(ac.MATCH_BOUNDARY_ANYWHERE, 1);
  Assert.equal(ac.MATCH_BOUNDARY, 2);
  Assert.equal(ac.MATCH_BEGINNING, 3);
  Assert.equal(ac.MATCH_ANYWHERE_UNMODIFIED, 4);
  Assert.equal(ac.MATCH_BEGINNING_CASE_SENSITIVE, 5);
  Assert.equal(ac.BEHAVIOR_HISTORY, 1 << 0);
  Assert.equal(ac.BEHAVIOR_TYPED, 1 << 5);
  Assert.equal(ac.BEHAVIOR_RESTRICT, 1 << 8);
  Assert.equal(ac.BEHAVIOR_SEARCHES, 1 << 9);
  Assert.ok(!("BEHAVIOR_SEARCH" in ac));
});

add_task(function test_153_constants() {
  let ac = Ci.mozIPlacesAutoComplete153;
  Assert.equal(ac.MATCH_ANYWHERE, 0);
  Assert.equal(ac.MATCH_BOUNDARY, 2);
  Assert.equal(ac.MATCH_ANYWHERE_UNMODIFIED, 4);
  Assert.equal(ac.BEHAVIOR_SEARCH, 1 << 9);
  Assert.ok(!("MATCH_BEGINNING" in ac));
  Assert.ok(!("BEHAVIOR_SEARCHES" in ac));
});

add_task(async function test_153_constants_reach_sql() {
  // The Places SQL autocomplete function reads the 153 cenum values.
  async function match(text, matchBehavior) {
    let db = await PlacesUtils.promiseDBConnection();
    let rows = await db.execute(
      `
      SELECT AUTOCOMPLETE_MATCH(:text, 'http://mozilla.org/', 'Main title',
                                NULL, 1, 1, 1, NULL,
                                :matchBehavior, :searchBehavior, NULL)
      `,
      {
        text,
        matchBehavior,
        searchBehavior: Ci.mozIPlacesAutoComplete153.BEHAVIOR_HISTORY,
      }
    );
    return !!rows[0].getResultByIndex(0);
  }
  let ac = Ci.mozIPlacesAutoComplete153;
  Assert.ok(await match("ain", ac.MATCH_ANYWHERE));
  Assert.ok(!(await match("ain", ac.MATCH_BOUNDARY)));
  Assert.ok(await match("mai", ac.MATCH_BOUNDARY));
});
