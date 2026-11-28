// Any copyright is dedicated to the Public Domain.
// http://creativecommons.org/publicdomain/zero/1.0/
"use strict";

// nsIPKCS11ModuleDB, nsIPKCS11Module and nsIPKCS11Slot are declared as in
// Firefox 52; the later declarations live on the 153 twins, which the same
// objects implement.

do_get_profile();

function enumerate(enumerator, iface) {
  let result = [];
  while (enumerator.hasMoreElements()) {
    result.push(enumerator.getNext().QueryInterface(iface));
  }
  return result;
}

add_task(async function test_pkcs11_52() {
  equal(Ci.nsIPKCS11ModuleDB.number, "{ff9fbcd7-9517-4334-b97a-ceed78909974}");
  equal(Ci.nsIPKCS11Module.number, "{8a44bdf9-d1a5-4734-bd5a-34ed7fe564c2}");
  equal(Ci.nsIPKCS11Slot.number, "{c2d4f296-ee60-11d4-998b-00b0d02354a0}");
  notEqual(Ci.nsIPKCS11ModuleDB153.number, Ci.nsIPKCS11ModuleDB.number);
  notEqual(Ci.nsIPKCS11Module153.number, Ci.nsIPKCS11Module.number);
  notEqual(Ci.nsIPKCS11Slot153.number, Ci.nsIPKCS11Slot.number);

  let moduleDB = Cc["@mozilla.org/security/pkcs11moduledb;1"].getService(
    Ci.nsIPKCS11ModuleDB
  );
  ok("getInternal" in moduleDB, "52 getInternal is present");
  ok("toggleFIPSMode" in moduleDB, "52 toggleFIPSMode is present");
  ok(!("addModule" in moduleDB), "153 addModule is absent");
  ok(!("listModules153" in moduleDB), "153 listModules153 is absent");
  equal(typeof moduleDB.canToggleFIPS, "boolean");
  ok(!moduleDB.isFIPSEnabled, "FIPS is off by default");

  let modules = enumerate(moduleDB.listModules(), Ci.nsIPKCS11Module);
  let internal = modules.find(m => m.name == "NSS Internal PKCS #11 Module");
  ok(internal, "listModules returns the internal module synchronously");
  ok(!("slots" in internal), "153 slots is absent from a 52 module");
  equal(
    moduleDB.findModuleByName("NSS Internal PKCS #11 Module").name,
    internal.name
  );

  let slots = enumerate(internal.listSlots(), Ci.nsIPKCS11Slot);
  ok(slots.length, "listSlots returns the internal slots");
  let slot = slots[0];
  ok(!("getToken153" in slot), "153 getToken153 is absent from a 52 slot");
  equal(internal.findSlotByName(slot.name).name, slot.name);
  let token = slot.getToken();
  ok(token instanceof Ci.nsIPK11Token, "52 getToken returns nsIPK11Token");
  ok(token.QueryInterface(Ci.nsIPKCS11Token).tokenName);

  let moduleDB153 = moduleDB.QueryInterface(Ci.nsIPKCS11ModuleDB153);
  let modules153 = await moduleDB153.listModules153();
  let internal153 = modules153.find(
    m => m.name == "NSS Internal PKCS #11 Module"
  );
  ok(internal153.slots.length, "153 slots array is present");
  ok(
    internal153.slots[0].getToken153() instanceof Ci.nsIPKCS11Token,
    "153 getToken153 returns nsIPKCS11Token"
  );
  ok(internal153 instanceof Ci.nsIPKCS11Module, "module answers both twins");
  ok(
    internal153.slots[0] instanceof Ci.nsIPKCS11Slot,
    "slot answers both twins"
  );
});
