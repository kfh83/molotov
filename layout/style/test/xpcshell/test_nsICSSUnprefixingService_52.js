/* Any copyright is dedicated to the Public Domain.
   http://creativecommons.org/publicdomain/zero/1.0/ */

"use strict";

// nsICSSUnprefixingService is declared as in Firefox 52.

add_task(function test_iid() {
  Assert.equal(
    Ci.nsICSSUnprefixingService.number,
    "{a5d6e2f4-d3ec-11e4-b002-782bcbaebb28}"
  );
});
