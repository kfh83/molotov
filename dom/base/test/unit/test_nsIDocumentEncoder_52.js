// nsIDocumentEncoder and nsIDocumentEncoderNodeFixup are declared as in
// Firefox 52; later members live on the *153 twins. The 52 contracts
// (@mozilla.org/layout/documentEncoder;1?type=...) are registered again.

function run_test() {
  Assert.equal(
    Ci.nsIDocumentEncoder.number,
    "{21f112df-d96f-47da-bfcb-5331273003d1}"
  );
  Assert.equal(
    Ci.nsIDocumentEncoderNodeFixup.number,
    "{3d9371d8-a2ad-403e-8b0e-8885ad3562e3}"
  );
  Assert.notEqual(
    Ci.nsIDocumentEncoder153.number,
    Ci.nsIDocumentEncoder.number
  );
  Assert.notEqual(
    Ci.nsIDocumentEncoderNodeFixup153.number,
    Ci.nsIDocumentEncoderNodeFixup.number
  );

  // 52-only and later-only flags.
  Assert.equal(Ci.nsIDocumentEncoder.OutputEncodeW3CEntities, 1 << 8);
  Assert.equal(Ci.nsIDocumentEncoder153.OutputEncodeW3CEntities, undefined);
  Assert.equal(Ci.nsIDocumentEncoder.RequiresReinitAfterOutput, undefined);
  Assert.equal(Ci.nsIDocumentEncoder153.RequiresReinitAfterOutput, 1 << 28);

  const encoder = Cc[
    "@mozilla.org/layout/documentEncoder;1?type=text/plain"
  ].createInstance(Ci.nsIDocumentEncoder);
  Assert.ok("init" in encoder);
  Assert.ok("setNode" in encoder);
  Assert.ok(!("init153" in encoder));
  Assert.ok(!("setNode153" in encoder));

  const encoder153 = encoder.QueryInterface(Ci.nsIDocumentEncoder153);
  const doc = new DOMParser().parseFromString("<p>molotov</p>", "text/html");
  encoder153.init153(doc, "text/plain", 0);
  Assert.equal(encoder153.encodeToString().trim(), "molotov");

  Assert.ok(
    Cc["@mozilla.org/layout/htmlCopyEncoder;1"].createInstance(
      Ci.nsIDocumentEncoder
    )
  );
}
