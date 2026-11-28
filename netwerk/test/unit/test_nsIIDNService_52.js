// nsIIDNService is declared as in Firefox 52 (isACE, normalize, and
// convertToDisplayIDN with an out isASCII); nsIIDNService153 keeps the later
// declaration, whose one-argument convertToDisplayIDN is convertToDisplayIDN153
// in script.

"use strict";

add_task(function test_nsIIDNService_52() {
  Assert.equal(
    Ci.nsIIDNService.number,
    "{a592a60e-3621-4f19-a318-2bf233cfad3e}"
  );
  Assert.notEqual(Ci.nsIIDNService153.number, Ci.nsIIDNService.number);

  const present52 = [
    "convertUTF8toACE",
    "convertACEtoUTF8",
    "isACE",
    "normalize",
    "convertToDisplayIDN",
  ];
  const absent = ["domainToASCII", "domainToDisplay", "convertToDisplayIDN153"];
  const sb = Cu.Sandbox(Services.scriptSecurityManager.getSystemPrincipal(), {
    freshCompartment: true,
  });
  sb.names = present52.concat(absent);
  Assert.deepEqual(
    Cu.evalInSandbox(
      `const idn = Components.classes["@mozilla.org/network/idn-service;1"]
         .getService(Components.interfaces.nsIIDNService);
       names.map(n => n in idn);`,
      sb,
      undefined,
      "resource://gre/modules/test_nsIIDNService_52.js"
    ),
    present52.map(() => true).concat(absent.map(() => false))
  );

  const idn = Cc["@mozilla.org/network/idn-service;1"].getService(
    Ci.nsIIDNService
  );
  Assert.ok(idn.isACE("xn--bcher-kva.de"));
  Assert.ok(idn.isACE("www.XN--bcher-kva.de"));
  Assert.ok(!idn.isACE("example.com"));
  Assert.ok(!idn.isACE("axn--b.com"));

  Assert.equal(idn.normalize("WWW.Example.COM"), "www.example.com");
  Assert.equal(idn.normalize("XN--BCHER-KVA.de"), "b\u00fccher.de");
  Assert.equal(idn.normalize("b\u00fccher\u3002de"), "b\u00fccher.de");

  Assert.equal(idn.convertUTF8toACE("b\u00fccher.de"), "xn--bcher-kva.de");
  Assert.equal(idn.convertACEtoUTF8("xn--bcher-kva.de"), "b\u00fccher.de");

  const isASCII = {};
  Assert.equal(idn.convertToDisplayIDN("Example.COM", isASCII), "example.com");
  Assert.ok(isASCII.value);
  Assert.equal(
    idn.convertToDisplayIDN("xn--ll-0ea.cat", isASCII),
    "l\u00b7l.cat"
  );
  Assert.ok(!isASCII.value);
  Assert.throws(() => idn.convertToDisplayIDN("example.com"), /arguments/);

  const idn153 = idn.QueryInterface(Ci.nsIIDNService153);
  Assert.equal(idn153.domainToASCII("b\u00fccher.de"), "xn--bcher-kva.de");
  Assert.equal(idn153.convertToDisplayIDN153("xn--ll-0ea.cat"), "l\u00b7l.cat");
  Assert.equal(idn153.domainToDisplay("xn--bcher-kva.de"), "b\u00fccher.de");
});
