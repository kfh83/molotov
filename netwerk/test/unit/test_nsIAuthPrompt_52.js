/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

// nsIAuthPrompt is declared as in Firefox 52 (no async members); the later
// declaration lives on nsIAuthPrompt153, which the same prompters implement.

"use strict";

const { Prompter } = ChromeUtils.importESModule(
  "resource://gre/modules/Prompter.sys.mjs"
);
const { LoginManagerAuthPromptFactory } = ChromeUtils.importESModule(
  "resource://gre/modules/LoginManagerAuthPrompter.sys.mjs"
);

function freshModalPrompter() {
  return Cc["@mozilla.org/prompter;1"]
    .getService(Ci.nsIPromptFactory)
    .getPrompt(null, Ci.nsIPrompt);
}

function freshLoginPrompter() {
  return Cc["@mozilla.org/passwordmanager/authpromptfactory;1"]
    .getService(Ci.nsIPromptFactory)
    .getPrompt(null, Ci.nsIAuthPrompt);
}

// The prompters' JS objects themselves (XPConnect wrappers of them are
// read-only), so a test can replace their methods.
function scriptModalPrompter() {
  return new Prompter().getPrompt(null, Ci.nsIPrompt);
}

function scriptLoginPrompter() {
  return new LoginManagerAuthPromptFactory().getPrompt(null, Ci.nsIAuthPrompt);
}

// Replaces the dialog step of a prompter so no window is opened.
function stubDialog(prompter, fill) {
  const seen = [];
  prompter.openPromptSync = args => {
    seen.push({ ...args });
    fill(args);
  };
  return seen;
}

add_task(function test_iids_and_constants() {
  Assert.equal(
    Ci.nsIAuthPrompt.number,
    "{358089f9-ee4b-4711-82fd-bcd07fc62061}"
  );
  Assert.notEqual(Ci.nsIAuthPrompt153.number, Ci.nsIAuthPrompt.number);

  for (const name of [
    "SAVE_PASSWORD_NEVER",
    "SAVE_PASSWORD_FOR_SESSION",
    "SAVE_PASSWORD_PERMANENTLY",
  ]) {
    Assert.equal(Ci.nsIAuthPrompt[name], Ci.nsIAuthPrompt153[name]);
  }
  Assert.equal(Ci.nsIAuthPrompt.SAVE_PASSWORD_PERMANENTLY, 2);
});

add_task(function test_modal_prompter_answers_both() {
  const prompter = scriptModalPrompter();
  Assert.equal(prompter.QueryInterface(Ci.nsIAuthPrompt), prompter);
  Assert.equal(prompter.QueryInterface(Ci.nsIAuthPrompt153), prompter);

  const seen = stubDialog(prompter, args => {
    args.ok = true;
    args.value = "typed";
    args.user = "me";
    args.pass = "secret";
  });
  const NEVER = Ci.nsIAuthPrompt.SAVE_PASSWORD_NEVER;

  const result = {};
  Assert.ok(prompter.prompt("Title", "Text", "realm", NEVER, "dflt", result));
  Assert.equal(result.value, "typed");
  Assert.equal(seen[0].promptType, "prompt");
  Assert.equal(seen[0].value, "dflt");

  const user = { value: "" };
  const pass = { value: "" };
  Assert.ok(
    prompter.promptUsernameAndPassword(
      "Title",
      "Text",
      "realm",
      NEVER,
      user,
      pass
    )
  );
  Assert.equal(user.value, "me");
  Assert.equal(pass.value, "secret");
  Assert.equal(seen[1].promptType, "promptUserAndPass");
  Assert.ok(!("checkLabel" in seen[1]));

  const pwd = { value: "" };
  Assert.ok(prompter.promptPassword("Title", "Text", "realm", NEVER, pwd));
  Assert.equal(pwd.value, "secret");
  Assert.equal(seen[2].promptType, "promptPassword");
  Assert.ok(!("checkLabel" in seen[2]));
});

add_task(function test_login_prompter_answers_both() {
  const prompter = freshLoginPrompter();
  Assert.equal(prompter.QueryInterface(Ci.nsIAuthPrompt153), prompter);
  Assert.equal(prompter.QueryInterface(Ci.nsIAuthPrompt), prompter);

  const fromWatcher = Services.ww.getNewAuthPrompter(null);
  Assert.equal(fromWatcher.QueryInterface(Ci.nsIAuthPrompt153), fromWatcher);
  Assert.equal(fromWatcher.QueryInterface(Ci.nsIAuthPrompt), fromWatcher);

  for (const name of [
    "prompt",
    "promptUsernameAndPassword",
    "promptPassword",
    "asyncPromptUsernameAndPassword",
    "asyncPromptPassword",
  ]) {
    Assert.equal(typeof prompter[name], "function", `prompter has ${name}`);
  }
});

// The 52 synchronous members wait for their async counterparts.
add_task(function test_login_prompter_sync_members() {
  const prompter = scriptLoginPrompter();
  const NEVER = Ci.nsIAuthPrompt.SAVE_PASSWORD_NEVER;

  prompter.asyncPromptPassword = async (title, text, realm, save, pwd) => {
    Assert.equal(realm, "http://example.com");
    Assert.equal(save, NEVER);
    await Promise.resolve();
    pwd.value = "secret";
    return { ok: true, password: pwd.value };
  };
  const pwd = { value: "" };
  Assert.ok(
    prompter.promptPassword("Title", "Text", "http://example.com", NEVER, pwd)
  );
  Assert.equal(pwd.value, "secret");

  prompter.asyncPromptUsernameAndPassword = async (
    title,
    text,
    realm,
    save,
    user,
    pass
  ) => {
    await Promise.resolve();
    user.value = "me";
    pass.value = "secret";
    return { ok: false, username: user.value, password: pass.value };
  };
  const user = { value: "" };
  const pass = { value: "" };
  Assert.ok(
    !prompter.promptUsernameAndPassword(
      "Title",
      "Text",
      "http://example.com",
      NEVER,
      user,
      pass
    )
  );
  Assert.equal(user.value, "me");
  Assert.equal(pass.value, "secret");

  prompter.asyncPromptPassword = async () => {
    throw Components.Exception("", Cr.NS_ERROR_NOT_IMPLEMENTED);
  };
  Assert.throws(
    () =>
      prompter.promptPassword("Title", "Text", "realm", NEVER, { value: "" }),
    /NS_ERROR_NOT_IMPLEMENTED/
  );
});
