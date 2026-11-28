/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

// nsIPrompt is declared as in Firefox 52; the later declaration lives on
// nsIPrompt153, which the same prompter objects implement.

"use strict";

const { MockRegistrar } = ChromeUtils.importESModule(
  "resource://testing-common/MockRegistrar.sys.mjs"
);
const { Prompter } = ChromeUtils.importESModule(
  "resource://gre/modules/Prompter.sys.mjs"
);

function freshPrompter() {
  return Cc["@mozilla.org/prompter;1"]
    .getService(Ci.nsIPromptFactory)
    .getPrompt(null, Ci.nsIPrompt);
}

// The prompter's JS object itself (XPConnect wrappers of it are read-only),
// so a test can replace its methods.
function scriptPrompter() {
  return new Prompter().getPrompt(null, Ci.nsIPrompt);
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
  Assert.equal(Ci.nsIPrompt.number, "{a63f70c0-148b-11d3-9333-00104ba0fd40}");
  Assert.notEqual(Ci.nsIPrompt153.number, Ci.nsIPrompt.number);

  for (const name of [
    "SHOW_SPINNER",
    "BUTTON_NONE",
    "BUTTON_NONE_ENABLE_BIT",
    "BUTTON_POS_1_IS_SECONDARY",
    "MODAL_TYPE_CONTENT",
    "MODAL_TYPE_TAB",
    "MODAL_TYPE_WINDOW",
    "MODAL_TYPE_INTERNAL_WINDOW",
  ]) {
    Assert.equal(Ci.nsIPrompt[name], undefined, `nsIPrompt lacks ${name}`);
    Assert.notEqual(
      Ci.nsIPrompt153[name],
      undefined,
      `nsIPrompt153 has ${name}`
    );
  }
  Assert.equal(Ci.nsIPrompt153.MODAL_TYPE_TAB, 2);

  Assert.equal(Ci.nsIPrompt.BUTTON_POS_0_DEFAULT, 0);
  Assert.equal(Ci.nsIPrompt.BUTTON_POS_2_DEFAULT, 1 << 25);
  Assert.equal(Ci.nsIPrompt.BUTTON_DELAY_ENABLE, 1 << 26);
  Assert.equal(
    Ci.nsIPrompt.STD_OK_CANCEL_BUTTONS,
    Ci.nsIPrompt153.STD_OK_CANCEL_BUTTONS
  );
});

add_task(function test_prompter_answers_both() {
  const prompter = freshPrompter();
  Assert.equal(prompter.QueryInterface(Ci.nsIPrompt153), prompter);
  Assert.equal(prompter.QueryInterface(Ci.nsIPrompt), prompter);

  const fromWatcher = Services.ww.getNewPrompter(null);
  Assert.equal(fromWatcher.QueryInterface(Ci.nsIPrompt153), fromWatcher);

  // The 52 members and their 153 twins (JS names promptPassword153,
  // promptUsernameAndPassword153, select153).
  for (const name of [
    "alert",
    "alertCheck",
    "confirm",
    "confirmCheck",
    "confirmEx",
    "prompt",
    "promptPassword",
    "promptUsernameAndPassword",
    "select",
    "promptPassword153",
    "promptUsernameAndPassword153",
    "select153",
  ]) {
    Assert.equal(typeof prompter[name], "function", `prompter has ${name}`);
  }
});

add_task(function test_52_prompt_password_has_checkbox() {
  const prompter = scriptPrompter();
  const seen = stubDialog(prompter, args => {
    args.ok = true;
    args.pass = "secret";
    args.checked = true;
  });

  const pass = { value: "" };
  const check = { value: false };
  Assert.ok(prompter.promptPassword("Title", "Text", pass, "Remember", check));
  Assert.equal(pass.value, "secret");
  Assert.equal(check.value, true);
  Assert.equal(seen[0].promptType, "promptPassword");
  Assert.equal(seen[0].checkLabel, "Remember");
  Assert.equal(seen[0].checked, false);

  const pass153 = { value: "" };
  Assert.ok(prompter.promptPassword153("Title", "Text", pass153));
  Assert.equal(pass153.value, "secret");
  Assert.ok(!("checkLabel" in seen[1]));
});

add_task(function test_52_prompt_username_and_password_has_checkbox() {
  const prompter = scriptPrompter();
  const seen = stubDialog(prompter, args => {
    args.ok = true;
    args.user = "me";
    args.pass = "secret";
    args.checked = true;
  });

  const user = { value: "" };
  const pass = { value: "" };
  const check = { value: false };
  Assert.ok(
    prompter.promptUsernameAndPassword(
      "Title",
      "Text",
      user,
      pass,
      "Remember",
      check
    )
  );
  Assert.equal(user.value, "me");
  Assert.equal(pass.value, "secret");
  Assert.equal(check.value, true);
  Assert.equal(seen[0].promptType, "promptUserAndPass");
  Assert.equal(seen[0].checkLabel, "Remember");

  const user153 = { value: "" };
  const pass153 = { value: "" };
  Assert.ok(
    prompter.promptUsernameAndPassword153("Title", "Text", user153, pass153)
  );
  Assert.equal(user153.value, "me");
  Assert.ok(!("checkLabel" in seen[1]));
});

add_task(function test_52_select_takes_count() {
  const prompter = scriptPrompter();
  const seen = stubDialog(prompter, args => {
    args.ok = true;
    args.selected = 1;
  });

  const selected = {};
  Assert.ok(prompter.select("Title", "Text", 2, ["a", "b"], selected));
  Assert.equal(selected.value, 1);
  Assert.deepEqual(seen[0].list, ["a", "b"]);

  const selected153 = {};
  Assert.ok(prompter.select153("Title", "Text", ["c", "d"], selected153));
  Assert.equal(selected153.value, 1);
  Assert.deepEqual(seen[1].list, ["c", "d"]);
});

// PSM asks for the token password through the 52 nsIPrompt.promptPassword
// (with a null checkbox label), reaching the real prompter from native code.
add_task(function test_native_caller_uses_52_prompt_password() {
  do_get_profile();

  const prompter = scriptPrompter();
  const calls = [];
  prompter.nsIPrompt_promptPassword = (
    channel,
    title,
    text,
    pass,
    checkLabel,
    checkValue
  ) => {
    calls.push({ checkLabel, checkValue: checkValue.value });
    pass.value = "hunter2";
    return true;
  };
  prompter.promptPassword153 = () => {
    Assert.ok(false, "native code should not reach promptPassword153");
    return false;
  };

  const watcherCID = MockRegistrar.register(
    "@mozilla.org/embedcomp/window-watcher;1",
    {
      getNewPrompter: () => prompter,
      QueryInterface: ChromeUtils.generateQI([
        "nsIWindowWatcher",
        "nsIWindowWatcher153",
      ]),
    }
  );
  registerCleanupFunction(() => MockRegistrar.unregister(watcherCID));

  const token = Cc["@mozilla.org/security/internalkeytoken;1"].createInstance(
    Ci.nsIPKCS11Token
  );
  token.changePassword("", "hunter2");
  token.logout();

  Cc["@mozilla.org/security/sdr;1"]
    .getService(Ci.nsISecretDecoderRing)
    .encryptString("poke");

  Assert.equal(calls.length, 1);
  Assert.equal(calls[0].checkLabel, null);
  Assert.equal(calls[0].checkValue, false);
});
