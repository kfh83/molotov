/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

// nsICrashService is declared as in Firefox 52 (void addCrash, 52 process
// types); the later declaration lives on nsICrashService153, whose
// Promise-returning addCrash is addCrash153.

"use strict";

add_task(function test_iids_and_constants() {
  Assert.equal(
    Ci.nsICrashService.number,
    "{f60d76e5-62c3-4f58-89f6-b726c2b7bc20}"
  );
  Assert.equal(
    Ci.nsICrashService153.number,
    "{91ad71ca-ded3-44e1-a895-7336ea626a39}"
  );
  Assert.equal(Ci.nsICrashService.PROCESS_TYPE_MAIN, 0);
  Assert.equal(Ci.nsICrashService.PROCESS_TYPE_CONTENT, 1);
  Assert.equal(Ci.nsICrashService.PROCESS_TYPE_PLUGIN, 2);
  Assert.equal(Ci.nsICrashService.PROCESS_TYPE_GMPLUGIN, 3);
  Assert.equal(Ci.nsICrashService.PROCESS_TYPE_GPU, 4);
  Assert.equal(Ci.nsICrashService153.PROCESS_TYPE_MAIN, undefined);
  Assert.equal(
    Ci.nsICrashService.CRASH_TYPE_HANG,
    Ci.nsICrashService153.CRASH_TYPE_HANG
  );
});

add_task(function test_service() {
  let cs = Cc["@mozilla.org/crashservice;1"].getService(Ci.nsICrashService);
  Assert.ok(cs.QueryInterface(Ci.nsICrashService153));
  Assert.equal(typeof cs.addCrash, "function");
  Assert.equal(typeof cs.addCrash153, "function");

  // NPAPI plugin processes are gone.
  Assert.throws(
    () =>
      cs.addCrash(
        Ci.nsICrashService.PROCESS_TYPE_PLUGIN,
        Ci.nsICrashService.CRASH_TYPE_CRASH,
        "test_nsICrashService_52"
      ),
    /NS_ERROR_NOT_IMPLEMENTED/
  );

  // An unknown crash type makes the 153 implementation reject; the 52 call
  // itself returns nothing.
  Assert.equal(
    cs.addCrash(
      Ci.nsICrashService.PROCESS_TYPE_CONTENT,
      -1,
      "test_nsICrashService_52"
    ),
    undefined
  );
});
