// nsITCPSocketCallback and nsIUDPSocketInternal are declared as in Firefox 52;
// the later shapes are nsITCPSocketCallback153 and nsIUDPSocketInternal153.

function run_test() {
  Assert.equal(
    Ci.nsITCPSocketCallback.number,
    "{ac2c4b69-cb79-4767-b1ce-bcf62945cd39}"
  );
  Assert.equal(
    Ci.nsIUDPSocketInternal.number,
    "{613dd3ad-598b-4da9-ad63-bbda50c20098}"
  );
  Assert.notEqual(
    Ci.nsITCPSocketCallback153.number,
    Ci.nsITCPSocketCallback.number
  );
  Assert.notEqual(
    Ci.nsIUDPSocketInternal153.number,
    Ci.nsIUDPSocketInternal.number
  );
  Assert.equal(Ci.nsITCPSocketCallback.BUFFER_SIZE, 65536);
  Assert.equal(Ci.nsITCPSocketCallback153.BUFFER_SIZE, 65536);

  // A script callback implementing both twins answers both QIs.
  const callback = {
    QueryInterface: ChromeUtils.generateQI([
      "nsITCPSocketCallback",
      "nsITCPSocketCallback153",
    ]),
  };
  Assert.ok(callback.QueryInterface(Ci.nsITCPSocketCallback));
  Assert.ok(callback.QueryInterface(Ci.nsITCPSocketCallback153));
}
