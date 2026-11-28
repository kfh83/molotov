function run_test() {
  let urlUtils = Cc["@mozilla.org/url-classifier/utils;1"].getService(
    Ci.nsIUrlClassifierUtils153
  );

  // No list at all.
  let requestNoList = urlUtils.makeUpdateRequestV4153([], []);

  // Only one valid list name.
  let requestOneValid = urlUtils.makeUpdateRequestV4153(["goog-phish-proto"],
  ["AAAAAA"]);

  // Only one invalid list name.
  let requestOneInvalid = urlUtils.makeUpdateRequestV4153(["bad-list-name"],
  ["AAAAAA"]);

  // One valid and one invalid list name.
  let requestOneInvalidOneValid = urlUtils.makeUpdateRequestV4153(["goog-phish-proto", "bad-list-name"],
  ["AAAAAA", "AAAAAA"]);

  equal(requestNoList, requestOneInvalid);
  equal(requestOneValid, requestOneInvalidOneValid);
}
