/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

const lazy = {};

ChromeUtils.defineESModuleGetters(lazy, {
  LoginHelper: "resource://gre/modules/LoginHelper.sys.mjs",
});

// Logins reach script as XPConnect wrappers. Without class info a wrapper
// exposes only the interfaces it was queried for in that scope (often just the
// 52 nsILoginInfo a method returned), so 153 members such as `origin` would be
// missing. With class info every wrapper exposes all of them. nsILoginInfo153
// comes first so its optional-argument `init` wins the shared name.
const LOGIN_INFO_INTERFACES = [
  Ci.nsILoginInfo153,
  Ci.nsILoginInfo,
  Ci.nsILoginMetaInfo153,
  Ci.nsILoginMetaInfo,
];

// One class info object for all logins, so XPConnect shares their prototype.
const loginInfoClassInfo = {
  QueryInterface: ChromeUtils.generateQI(["nsIClassInfo"]),
  getInterfaces(count) {
    count.value = LOGIN_INFO_INTERFACES.length;
    return LOGIN_INFO_INTERFACES;
  },
  getScriptableHelper() {
    return null;
  },
  contractID: "@mozilla.org/login-manager/loginInfo;1",
  classDescription: "LoginInfo",
  classID: Components.ID("{0f2f347c-1e4f-40cc-8efd-792dea70a85e}"),
  flags: 0,
};

export function nsLoginInfo() {}

nsLoginInfo.prototype = {
  classID: Components.ID("{0f2f347c-1e4f-40cc-8efd-792dea70a85e}"),
  QueryInterface(iid) {
    if (iid.equals(Ci.nsIClassInfo)) {
      return loginInfoClassInfo;
    }
    if (
      iid.equals(Ci.nsISupports) ||
      LOGIN_INFO_INTERFACES.some(iface => iid.equals(iface))
    ) {
      return this;
    }
    throw Components.Exception("", Cr.NS_ERROR_NO_INTERFACE);
  },

  //
  // nsILoginInfo interfaces...
  //

  origin: null,
  formActionOrigin: null,
  httpRealm: null,
  username: null,
  password: null,
  usernameField: null,
  passwordField: null,
  unknownFields: null,

  everSynced: false,
  syncCounter: 0,

  get displayOrigin() {
    let displayOrigin = this.origin;
    try {
      let uri = Services.io.newURI(this.origin);
      // Fallback to handle file: URIs
      displayOrigin = uri.displayHostPort || this.origin;
    } catch (ex) {
      // Fallback to this.origin set above in case a URI can't be contructed e.g.
      // file://
    }

    if (this.httpRealm === null) {
      return displayOrigin;
    }

    return `${displayOrigin} (${this.httpRealm})`;
  },

  /**
   * @deprecated Use `origin` instead.
   */
  get hostname() {
    return this.origin;
  },

  set hostname(aHostname) {
    this.origin = aHostname;
  },

  /**
   * @deprecated Use `formActionOrigin` instead.
   */
  get formSubmitURL() {
    return this.formActionOrigin;
  },

  set formSubmitURL(aFormSubmitURL) {
    this.formActionOrigin = aFormSubmitURL;
  },

  init(
    aOrigin,
    aFormActionOrigin,
    aHttpRealm,
    aUsername,
    aPassword,
    aUsernameField = "",
    aPasswordField = ""
  ) {
    this.origin = aOrigin;
    this.formActionOrigin = aFormActionOrigin;
    this.httpRealm = aHttpRealm;
    this.username = aUsername;
    this.password = aPassword;
    this.usernameField = aUsernameField || "";
    this.passwordField = aPasswordField || "";
  },

  matches(aLogin, ignorePassword) {
    return lazy.LoginHelper.doLoginsMatch(this, aLogin, {
      ignorePassword,
    });
  },

  equals(aLogin) {
    if (
      this.origin != aLogin.origin ||
      this.formActionOrigin != aLogin.formActionOrigin ||
      this.httpRealm != aLogin.httpRealm ||
      this.username != aLogin.username ||
      this.password != aLogin.password ||
      this.usernameField != aLogin.usernameField ||
      this.passwordField != aLogin.passwordField
    ) {
      return false;
    }

    return true;
  },

  clone() {
    let clone = Cc["@mozilla.org/login-manager/loginInfo;1"].createInstance(
      Ci.nsILoginInfo153
    );
    clone.init(
      this.origin,
      this.formActionOrigin,
      this.httpRealm,
      this.username,
      this.password,
      this.usernameField,
      this.passwordField
    );

    // Copy nsILoginMetaInfo props
    clone.QueryInterface(Ci.nsILoginMetaInfo153);
    clone.guid = this.guid;
    clone.timeCreated = this.timeCreated;
    clone.timeLastUsed = this.timeLastUsed;
    clone.timePasswordChanged = this.timePasswordChanged;
    clone.timesUsed = this.timesUsed;
    clone.timeLastBreachAlertDismissed = this.timeLastBreachAlertDismissed;
    clone.syncCounter = this.syncCounter;
    clone.everSynced = this.everSynced;

    // Unknown fields from other clients
    clone.unknownFields = this.unknownFields;

    return clone;
  },

  //
  // nsILoginMetaInfo interfaces...
  //

  guid: null,
  timeCreated: null,
  timeLastUsed: null,
  timePasswordChanged: null,
  timesUsed: null,
  timeLastBreachAlertDismissed: null,
}; // end of nsLoginInfo implementation
