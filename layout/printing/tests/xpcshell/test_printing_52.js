/* Any copyright is dedicated to the Public Domain.
   http://creativecommons.org/publicdomain/zero/1.0/ */

"use strict";

// The print progress interfaces are declared as in Firefox 52.

add_task(function test_iids() {
  Assert.equal(
    Ci.nsIPrintProgress.number,
    "{05f4fb88-e568-4d35-b394-ce0aa3eea6fc}"
  );
  Assert.equal(
    Ci.nsIPrintProgressParams.number,
    "{ca89b55b-6faf-4051-9645-1c03ef5108f8}"
  );
  Assert.equal(
    Ci.nsIPrintStatusFeedback.number,
    "{8eb6ffc9-715c-487e-927c-c56139229548}"
  );
});

add_task(function test_js_params() {
  const params = {
    QueryInterface: ChromeUtils.generateQI(["nsIPrintProgressParams"]),
    docTitle: "title",
    docURL: "about:blank",
  };
  const wrapped = params.QueryInterface(Ci.nsIPrintProgressParams);
  Assert.equal(wrapped.docTitle, "title");
});
