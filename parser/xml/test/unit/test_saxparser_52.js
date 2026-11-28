/* Any copyright is dedicated to the Public Domain.
   http://creativecommons.org/publicdomain/zero/1.0/ */

"use strict";

// The SAX interfaces and nsIExtendedExpatSink are declared as in Firefox 52.

const IIDS = {
  nsIMozSAXXMLDeclarationHandler: "{c0e461cb-0e5e-284c-b97d-cffeec467eba}",
  nsISAXAttributes: "{e347005e-6cd0-11da-be43-001422106990}",
  nsISAXContentHandler: "{2a99c757-dfee-4806-bff3-f721440412e0}",
  nsISAXDTDHandler: "{4d01f225-6cc5-11da-be43-001422106990}",
  nsISAXErrorHandler: "{e02b6693-6cca-11da-be43-001422106990}",
  nsISAXLexicalHandler: "{23c26a56-adff-440c-8caf-95c2dc2e399b}",
  nsISAXLocator: "{7a307c6c-6cc9-11da-be43-001422106990}",
  nsISAXMutableAttributes: "{8b1de83d-cebb-49fa-8245-c0fe319eb7b6}",
  nsISAXXMLFilter: "{77a22cf0-6cdf-11da-be43-001422106990}",
  nsISAXXMLReader: "{5b1de802-9091-454f-9972-5753c0d0c70e}",
  nsIExtendedExpatSink: "{5e3e4f0c-7b77-47ca-a7c5-a3d87f2a9c82}",
};

add_task(function test_iids() {
  for (const [name, iid] of Object.entries(IIDS)) {
    Assert.ok(name in Ci, name);
    Assert.equal(Ci[name].number, iid, name);
  }
});

add_task(function test_js_handler() {
  // Content handlers are implemented by script in 52.
  let started = false;
  const handler = {
    QueryInterface: ChromeUtils.generateQI(["nsISAXContentHandler"]),
    startDocument() {
      started = true;
    },
  };
  const wrapped = handler.QueryInterface(Ci.nsISAXContentHandler);
  wrapped.startDocument();
  Assert.ok(started);
});
