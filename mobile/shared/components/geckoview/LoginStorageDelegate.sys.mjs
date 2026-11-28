/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

import { GeckoViewUtils } from "resource://gre/modules/GeckoViewUtils.sys.mjs";

const lazy = {};

ChromeUtils.defineESModuleGetters(lazy, {
  GeckoViewAutocomplete: "resource://gre/modules/GeckoViewAutocomplete.sys.mjs",
  GeckoViewPrompter: "resource://gre/modules/GeckoViewPrompter.sys.mjs",
  LoginEntry: "resource://gre/modules/GeckoViewAutocomplete.sys.mjs",
});

const { debug, warn } = GeckoViewUtils.initLogging("LoginStorageDelegate");

// Sync with  LoginSaveOption.Hint in Autocomplete.java.
const LoginStorageHint = {
  NONE: 0,
  GENERATED: 1 << 0,
  LOW_CONFIDENCE: 1 << 1,
};

export class LoginStorageDelegate {
  _createMessage({ dismissed, autoSavedLoginGuid }, aLogins) {
    let hint = LoginStorageHint.NONE;
    if (dismissed) {
      hint |= LoginStorageHint.LOW_CONFIDENCE;
    }
    if (autoSavedLoginGuid) {
      hint |= LoginStorageHint.GENERATED;
    }
    return {
      // Sync with PromptController
      type: "Autocomplete:Save:Login",
      hint,
      logins: aLogins,
    };
  }

  promptToSavePassword153(aBrowser, aLogin, dismissed = false) {
    const prompt = new lazy.GeckoViewPrompter(aBrowser.documentGlobal);
    prompt.asyncShowPrompt(
      this._createMessage({ dismissed }, [
        lazy.LoginEntry.fromLoginInfo(aLogin),
      ]),
      result => {
        const selectedLogin = result?.selection?.value;

        if (!selectedLogin) {
          return;
        }

        const loginInfo = lazy.LoginEntry.parse(selectedLogin).toLoginInfo();
        Services.obs.notifyObservers(loginInfo, "passwordmgr-prompt-save");

        lazy.GeckoViewAutocomplete.onLoginSave(selectedLogin);
      }
    );

    return {
      dismiss() {
        prompt.dismiss();
      },
    };
  }

  promptToChangePassword153(
    aBrowser,
    aOldLogin,
    aNewLogin,
    dismissed = false,
    notifySaved,
    autoSavedLoginGuid = ""
  ) {
    const newLogin = lazy.LoginEntry.fromLoginInfo(aOldLogin || aNewLogin);
    const oldGuid = (aOldLogin && newLogin.guid) || null;
    newLogin.origin = aNewLogin.origin;
    newLogin.formActionOrigin = aNewLogin.formActionOrigin;
    newLogin.password = aNewLogin.password;
    newLogin.username = aNewLogin.username;

    const prompt = new lazy.GeckoViewPrompter(aBrowser.documentGlobal);
    prompt.asyncShowPrompt(
      this._createMessage({ dismissed, autoSavedLoginGuid }, [newLogin]),
      result => {
        const selectedLogin = result?.selection?.value;

        if (!selectedLogin) {
          return;
        }

        lazy.GeckoViewAutocomplete.onLoginSave(selectedLogin);

        const loginInfo = lazy.LoginEntry.parse(selectedLogin).toLoginInfo();
        Services.obs.notifyObservers(
          loginInfo,
          "passwordmgr-prompt-change",
          oldGuid
        );
      }
    );

    return {
      dismiss() {
        prompt.dismiss();
      },
    };
  }

  promptToChangePasswordWithUsernames153(aBrowser, aLogins, aNewLogin) {
    this.promptToChangePassword153(aBrowser, null /* oldLogin */, aNewLogin);
  }

  // nsILoginManagerPrompter (52)

  _browser52 = null;
  _opener52 = null;

  init(aWindow) {
    this._browser52 = null;
    this._opener52 = null;
    if (aWindow && !aWindow.isChromeWindow) {
      this._browser52 = aWindow.browsingContext?.top.embedderElement ?? null;
    }
  }

  get browser() {
    return this._browser52;
  }

  set browser(aBrowser) {
    this._browser52 = aBrowser;
  }

  get opener() {
    return this._opener52;
  }

  set opener(aOpener) {
    this._opener52 = aOpener;
  }

  _browserForPrompt52() {
    if (!this._browser52) {
      throw Components.Exception(
        "The prompter has no browser to show the prompt on",
        Cr.NS_ERROR_NOT_AVAILABLE
      );
    }
    return this._browser52;
  }

  promptToSavePassword(aLogin) {
    this.promptToSavePassword153(this._browserForPrompt52(), aLogin);
  }

  promptToChangePassword(aOldLogin, aNewLogin) {
    this.promptToChangePassword153(
      this._browserForPrompt52(),
      aOldLogin,
      aNewLogin
    );
  }

  promptToChangePasswordWithUsernames(aLogins, _count, aNewLogin) {
    this.promptToChangePasswordWithUsernames153(
      this._browserForPrompt52(),
      aLogins,
      aNewLogin
    );
  }
}

LoginStorageDelegate.prototype.classID = Components.ID(
  "{3d765750-1c3d-11ea-aaef-0800200c9a66}"
);
LoginStorageDelegate.prototype.QueryInterface = ChromeUtils.generateQI([
  "nsILoginManagerPrompter",
  "nsILoginManagerPrompter153",
]);
