"use strict";

function run_test() {
  var idnService = Cc["@mozilla.org/network/idn-service;1"].getService(
    Ci.nsIIDNService153
  );

  Assert.throws(() => {
    idnService.convertToDisplayIDN153("xn--");
  }, /MALFORMED/);
}
