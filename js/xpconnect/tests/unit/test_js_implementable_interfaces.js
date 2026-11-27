// Interfaces that 52 let JS implement and later versions marked builtinclass.
// A JS object must wrap as each of them again.

const SupportsInterfacePointer = Components.Constructor(
  "@mozilla.org/supports-interface-pointer;1",
  "nsISupportsInterfacePointer"
);

const INTERFACES = [
  "nsIHttpAuthManager",
  "nsIIOUtil",
  "nsILoadGroupChild",
  "nsIServiceManager",
  "nsIVersionComparator",
  "nsIXPCComponents_Classes",
  "nsIXPCComponents_Constructor",
  "nsIXPCComponents_Exception",
  "nsIXPCComponents_ID",
  "nsIXPCComponents_Interfaces",
  "nsIXPCComponents_Results",
  "nsIXPCComponents_utils_Sandbox",
  "xpcIJSWeakReference",
  "nsISupportsPrimitive",
  "nsISupportsPrimitive153",
  "nsISupportsID",
  "nsISupportsCString",
  "nsISupportsString",
  "nsISupportsPRBool",
  "nsISupportsPRUint8",
  "nsISupportsPRUint16",
  "nsISupportsPRUint32",
  "nsISupportsPRUint64",
  "nsISupportsPRTime",
  "nsISupportsChar",
  "nsISupportsPRInt16",
  "nsISupportsPRInt32",
  "nsISupportsPRInt64",
  "nsISupportsFloat",
  "nsISupportsDouble",
  "nsISupportsInterfacePointer",
  "nsICommandManager",
  "nsIZipEntry",
  "nsIDOMWindow",
  "nsIUUIDGenerator",
  "nsINestedURI",
  "nsINetAddr",
  "nsIFileMetadata",
];

function run_test() {
  for (const name of INTERFACES) {
    const ip = SupportsInterfacePointer();
    ip.data = { QueryInterface: ChromeUtils.generateQI([name]) };
    Assert.ok(ip.data.QueryInterface(Ci[name]) instanceof Ci[name], name);
  }

  // A JS nsIVersionComparator answers calls made through XPCOM.
  const ip = SupportsInterfacePointer();
  ip.data = {
    QueryInterface: ChromeUtils.generateQI(["nsIVersionComparator"]),
    compare: (a, b) => a.length - b.length,
  };
  Assert.equal(
    ip.data.QueryInterface(Ci.nsIVersionComparator).compare("1.10", "1.2"),
    1
  );
}
