/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

var loadCount = (this.loadCount || 0) + 1;

function LegacyComponent(aCID) {
  this.wrappedJSObject = this;
  this.cid = aCID;
  this.loadCount = loadCount;
  this.componentURI = __URI__;
}
LegacyComponent.prototype = {
  QueryInterface(aIID) {
    if (aIID.equals(Components.interfaces.nsISupports)) {
      return this;
    }
    throw Components.results.NS_ERROR_NO_INTERFACE;
  },
};

function makeFactory(aCID) {
  return {
    createInstance(outer, iid) {
      if (outer) {
        throw Components.results.NS_ERROR_NO_AGGREGATION;
      }
      return new LegacyComponent(aCID).QueryInterface(iid);
    },
    QueryInterface(aIID) {
      if (aIID.equals(Components.interfaces.nsIFactory) ||
          aIID.equals(Components.interfaces.nsISupports)) {
        return this;
      }
      throw Components.results.NS_ERROR_NO_INTERFACE;
    },
  };
}

function NSGetFactory(aCID) {
  return makeFactory(aCID.toString());
}
