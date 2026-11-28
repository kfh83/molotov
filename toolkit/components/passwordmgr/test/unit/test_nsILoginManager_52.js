/**
 * nsILoginInfo, nsILoginManager, nsILoginManagerCrypto and
 * nsILoginManagerPrompter are declared as in Firefox 52; the later
 * declarations live on the 153 twins, which the same JS objects implement.
 */

"use strict";

const ORIGIN = "http://www.example.com";

function isNotImplemented(e) {
  return e.result == Cr.NS_ERROR_NOT_IMPLEMENTED;
}

add_task(function test_iids() {
  Assert.equal(
    Ci.nsILoginInfo.number,
    "{c41b7dff-6b9b-42fe-b78d-113051facb05}"
  );
  Assert.equal(
    Ci.nsILoginManager.number,
    "{38c7f6af-7df9-49c7-b558-2776b24e6cc1}"
  );
  Assert.equal(
    Ci.nsILoginManagerCrypto.number,
    "{2030770e-542e-40cd-8061-cd9d4ad4227f}"
  );
  Assert.equal(
    Ci.nsILoginManagerPrompter.number,
    "{425f73b9-b2db-4e8a-88c5-9ac2512934ce}"
  );
  for (let name of [
    "nsILoginInfo",
    "nsILoginManager",
    "nsILoginManagerCrypto",
    "nsILoginManagerPrompter",
  ]) {
    Assert.notEqual(Ci[name + "153"].number, Ci[name].number, name);
  }
  Assert.equal(
    Ci.nsILoginManagerCrypto.ENCTYPE_SDR,
    Ci.nsILoginManagerCrypto153.ENCTYPE_SDR
  );
});

add_task(function test_loginInfo() {
  let login = Cc["@mozilla.org/login-manager/loginInfo;1"].createInstance(
    Ci.nsILoginInfo
  );
  login.init(ORIGIN, ORIGIN, null, "user", "pass", "uname", "pword");
  Assert.ok(login instanceof Ci.nsILoginInfo153);

  login.hostname = "https://www.example.org";
  login.formSubmitURL = "https://www.example.org/";
  Assert.equal(login.origin, "https://www.example.org");
  Assert.equal(login.formActionOrigin, "https://www.example.org/");
  Assert.equal(login.hostname, login.origin);
  Assert.ok(login.clone().equals(login));
});

add_task(async function test_loginManager() {
  let pwmgr = Services.logins;
  Assert.ok(pwmgr instanceof Ci.nsILoginManager);
  Assert.ok(pwmgr instanceof Ci.nsILoginManager153);
  Assert.equal(pwmgr.initializationPromise, pwmgr.initializationPromise153);

  pwmgr.removeAllLogins();
  Assert.equal(pwmgr.getAllLogins().length, 0);

  let login = new LoginInfo(ORIGIN, ORIGIN, null, "user", "pass", "u", "p");
  let added = pwmgr.addLogin(login);
  Assert.ok(added.QueryInterface(Ci.nsILoginMetaInfo).guid);
  Assert.equal(added.password, "pass");
  Assert.throws(() => pwmgr.addLogin(login), /This login already exists/);

  let count = {};
  let found = pwmgr.findLogins(count, ORIGIN, "", null);
  Assert.equal(count.value, 1);
  Assert.equal(found[0].username, "user");
  Assert.equal(pwmgr.countLogins(ORIGIN, "", null), 1);

  count = {};
  Assert.equal(pwmgr.getAllLogins(count).length, 1);
  Assert.equal(count.value, 1);
  Assert.equal((await pwmgr.getAllLogins153()).length, 1);

  count = {};
  found = pwmgr.searchLogins(count, newPropertyBag({ hostname: ORIGIN }));
  Assert.equal(count.value, 1);
  Assert.ok(found[0].equals(login));

  pwmgr.modifyLogin(
    found[0],
    newPropertyBag({
      formSubmitURL: "http://www.example.org",
      password: "pass2",
    })
  );
  found = pwmgr.findLogins({}, ORIGIN, "http://www.example.org", null);
  Assert.equal(found.length, 1);
  Assert.equal(found[0].password, "pass2");

  pwmgr.removeLogin(found[0]);
  Assert.equal(pwmgr.countLogins("", "", ""), 0);

  pwmgr.addLogin(login);
  pwmgr.removeAllLogins();
  Assert.equal((await pwmgr.getAllLogins153()).length, 0);

  Assert.throws(() => pwmgr.findLogins153(ORIGIN, "", null), isNotImplemented);
  Assert.throws(
    () => pwmgr.autoCompleteSearchAsync("", null, null, null),
    isNotImplemented
  );
});

add_task(function test_loginManager_disabledHosts() {
  let pwmgr = Services.logins;
  pwmgr.setLoginSavingEnabled("http://www.example.net", false);
  let count = {};
  let hosts = pwmgr.getAllDisabledHosts(count);
  Assert.equal(count.value, 1);
  Assert.deepEqual(hosts, ["http://www.example.net"]);
  Assert.deepEqual(pwmgr.getAllDisabledHosts153(), hosts);
  pwmgr.setLoginSavingEnabled("http://www.example.net", true);
  Assert.equal(pwmgr.getAllDisabledHosts().length, 0);
});

add_task(async function test_loginManagerCrypto() {
  let crypto = Cc["@mozilla.org/login-manager/crypto/SDR;1"].getService(
    Ci.nsILoginManagerCrypto
  );
  Assert.ok(crypto instanceof Ci.nsILoginManagerCrypto153);
  Assert.equal(crypto.defaultEncType, Ci.nsILoginManagerCrypto.ENCTYPE_SDR);
  let cipherText = crypto.encrypt("secret");
  Assert.equal(crypto.decrypt(cipherText), "secret");
  Assert.deepEqual(await crypto.decryptMany([cipherText]), ["secret"]);
});

add_task(function test_loginManagerPrompter() {
  if (!("@mozilla.org/login-manager/prompter/;1" in Cc)) {
    return;
  }
  let prompter = Cc["@mozilla.org/login-manager/prompter/;1"].createInstance(
    Ci.nsILoginManagerPrompter
  );
  Assert.ok(prompter instanceof Ci.nsILoginManagerPrompter153);
  Assert.equal(typeof prompter.promptToSavePassword153, "function");

  prompter.init(null);
  Assert.equal(prompter.browser, null);
  Assert.equal(prompter.opener, null);
  let login = new LoginInfo(ORIGIN, ORIGIN, null, "user", "pass");
  Assert.throws(
    () => prompter.promptToSavePassword(login),
    e => e.result == Cr.NS_ERROR_NOT_AVAILABLE
  );
});
