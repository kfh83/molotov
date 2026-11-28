/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

// amIWebInstallPrompt is declared as in Firefox 52 (nsIDOMElement browser,
// sized nsIVariant array plus count); the later declaration lives on
// amIWebInstallPrompt153. Applications implement either one.

add_task(function test_amIWebInstallPrompt_52() {
  Assert.equal(
    Ci.amIWebInstallPrompt.number,
    "{386906f1-4d18-45bf-bc81-5dcd68e42c3b}"
  );
  Assert.notEqual(
    Ci.amIWebInstallPrompt153.number,
    Ci.amIWebInstallPrompt.number
  );

  let calls = [];
  let prompt52 = {
    confirm(aBrowser, aUri, aInstalls, aCount) {
      calls.push({ aBrowser, aUri, aInstalls, aCount });
    },
    QueryInterface: ChromeUtils.generateQI(["amIWebInstallPrompt"]),
  };
  Assert.equal(prompt52.QueryInterface(Ci.amIWebInstallPrompt), prompt52);
  Assert.throws(
    () => prompt52.QueryInterface(Ci.amIWebInstallPrompt153),
    /NS_NOINTERFACE/
  );

  let uri = Services.io.newURI("http://example.com/");
  let install = { install() {} };
  prompt52
    .QueryInterface(Ci.amIWebInstallPrompt)
    .confirm(null, uri, [install], 1);
  Assert.equal(calls.length, 1);
  Assert.equal(calls[0].aCount, 1);
  Assert.equal(calls[0].aInstalls[0], install);
});
