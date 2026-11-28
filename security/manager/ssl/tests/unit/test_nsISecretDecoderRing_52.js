// Any copyright is dedicated to the Public Domain.
// http://creativecommons.org/publicdomain/zero/1.0/
"use strict";

// nsISecretDecoderRing is declared as in Firefox 52 (with changePassword);
// the asynchronous methods and login live on nsISecretDecoderRing153, which
// the same object implements.

do_get_profile();

add_task(async function test_sdr_52() {
  equal(
    Ci.nsISecretDecoderRing.number,
    "{0ec80360-075c-11d4-9fd4-00c04f1b83d8}"
  );
  notEqual(Ci.nsISecretDecoderRing153.number, Ci.nsISecretDecoderRing.number);

  let sdr = Cc["@mozilla.org/security/sdr;1"].getService(
    Ci.nsISecretDecoderRing
  );
  ok("changePassword" in sdr, "52 changePassword is present");
  ok(!("asyncEncryptStrings" in sdr), "153 asyncEncryptStrings is absent");
  ok(!("login" in sdr), "153 login is absent");

  let encrypted = sdr.encryptString("molotov");
  equal(sdr.decryptString(encrypted), "molotov");

  let sdr153 = sdr.QueryInterface(Ci.nsISecretDecoderRing153);
  ok("asyncDecryptStrings" in sdr153);
  deepEqual(await sdr153.asyncDecryptStrings([encrypted]), ["molotov"]);
});
