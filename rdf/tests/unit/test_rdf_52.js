/* Any copyright is dedicated to the Public Domain.
   http://creativecommons.org/publicdomain/zero/1.0/ */

"use strict";

// The RDF interfaces are declared as in Firefox 52.

const IIDS = {
  nsIRDFCompositeDataSource: "{96343820-307c-11d2-bc15-00805f912fe7}",
  nsIRDFContainer: "{d4214e90-fb94-11d2-bdd8-00104bde6048}",
  nsIRDFContainerUtils: "{d4214e91-fb94-11d2-bdd8-00104bde6048}",
  nsIRDFDataSource: "{0f78da58-8321-11d2-8eac-00805f29f370}",
  nsIRDFDelegateFactory: "{a1b89470-a124-11d3-be59-0020a6361667}",
  nsIRDFInMemoryDataSource: "{17c4e0aa-1dd2-11b2-8029-bf6f668de500}",
  nsIRDFInferDataSource: "{2b04860f-4017-40f6-8a57-784a1e35077a}",
  nsIRDFLiteral: "{e0c493d2-9542-11d2-8eb8-00805f29f370}",
  nsIRDFDate: "{e13a24e1-c77a-11d2-80be-006097b76b8e}",
  nsIRDFInt: "{e13a24e3-c77a-11d2-80be-006097b76b8e}",
  nsIRDFBlob: "{237f85a2-1dd2-11b2-94af-8122582fc45e}",
  nsIRDFNode: "{0f78da50-8321-11d2-8eac-00805f29f370}",
  nsIRDFObserver: "{3cc75360-484a-11d2-bc16-00805f912fe7}",
  nsIRDFPropagatableDataSource: "{5a9b4770-9fcb-4307-a12e-4b6708e78b97}",
  nsIRDFPurgeableDataSource: "{951700f0-fed0-11d2-bdd9-00104bde6048}",
  nsIRDFRemoteDataSource: "{1d297320-27f7-11d3-be01-000064657374}",
  nsIRDFResource: "{fb9686a7-719a-49dc-9107-10dea5739341}",
  nsIRDFService: "{bfd05261-834c-11d2-8eac-00805f29f370}",
  nsIRDFXMLParser: "{1831dd2e-1dd2-11b2-bdb3-86b7b50b70b5}",
  nsIRDFXMLSerializer: "{8ae1fbf8-1dd2-11b2-bd21-d728069cca92}",
  nsIRDFXMLSink: "{eb1a5d31-ab33-11d2-8ec6-00805f29f370}",
  nsIRDFXMLSinkObserver: "{eb1a5d30-ab33-11d2-8ec6-00805f29f370}",
  nsIRDFXMLSource: "{4da56f10-99fe-11d2-8ebb-00805f29f370}",
  rdfIDataSource: "{ebce86bd-1568-4a34-a808-9ccf9cde8087}",
  rdfISerializer: "{f0edfcdd-8bca-4d32-9226-7421001396a4}",
  rdfITripleVisitor: "{aafea151-c271-4505-9978-a100d292800c}",
};

add_task(function test_iids() {
  for (const [name, iid] of Object.entries(IIDS)) {
    Assert.ok(name in Ci, name);
    Assert.equal(Ci[name].number, iid, name);
  }
});

add_task(function test_js_observer() {
  // Observers and triple visitors are implemented by script in 52.
  let asserted = 0;
  const observer = {
    QueryInterface: ChromeUtils.generateQI(["nsIRDFObserver"]),
    onAssert() {
      asserted++;
    },
  };
  observer.QueryInterface(Ci.nsIRDFObserver).onAssert(null, null, null, null);
  Assert.equal(asserted, 1);
});
