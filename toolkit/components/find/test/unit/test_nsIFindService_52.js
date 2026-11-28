/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

// nsIFindService is declared as in Firefox 52; matchDiacritics lives on
// nsIFindService153, which derives from it.

function run_test() {
  Assert.equal(Ci.nsIFindService.number, "{5060b801-340e-11d5-be5b-b3e063ec6a3c}");
  Assert.notEqual(Ci.nsIFindService153.number, Ci.nsIFindService.number);

  const findService = Cc["@mozilla.org/find/find_service;1"].getService(
    Ci.nsIFindService
  );
  Assert.ok(!("matchDiacritics" in findService));
  findService.searchString = "molotov";
  findService.matchCase = true;
  Assert.equal(findService.searchString, "molotov");
  Assert.ok(findService.matchCase);
  Assert.ok(findService.wrapFind);

  const findService153 = findService.QueryInterface(Ci.nsIFindService153);
  Assert.ok(!findService153.matchDiacritics);
  findService153.matchDiacritics = true;
  Assert.ok(findService153.matchDiacritics);
  Assert.equal(findService153.searchString, "molotov");
}
