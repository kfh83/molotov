// The netwerk interfaces Firefox 52 declared and later versions removed are
// back with their 52 IIDs. Non-scriptable ones stay out of Ci, as in 52.

"use strict";

const SCRIPTABLE = [
  ["nsIApplicationCacheChannel", "6fa816b1-6d5f-4380-9704-054d0908cfa3"],
  ["nsIApplicationCacheContainer", "bbb80700-1f7f-4258-aff4-1743cc5a7d23"],
  ["nsIApplicationCacheService", "b8b6546c-6cec-4bda-82df-08e006a97b56"],
  ["nsIBrowserSearchInitObserver", "02256156-16e4-47f1-9979-76ff98ceb590"],
  ["nsIBrowserSearchService", "150ef720-bbe2-4169-b9f3-ef7ec0654ced"],
  ["nsICache", "d6c67f38-b39a-4582-8a48-4c4f8a56dfd0"],
  ["nsICacheDeviceInfo", "31d1c294-1dd2-11b2-be3a-c79230dca297"],
  ["nsICacheEntryDescriptor", "90b17d31-46aa-4fb1-a206-473c966cbc18"],
  ["nsICacheEntryInfo", "fab51c92-95c3-4468-b317-7de4d7588254"],
  ["nsICacheListener", "8eadf2ed-8cac-4961-8025-6da6d5827e74"],
  ["nsICacheMetaDataVisitor", "22f9a49c-3cf8-4c23-8006-54efb11ac562"],
  ["nsICacheService", "14dbe1e9-f3bc-45af-92f4-2c574fcd4e39"],
  ["nsICacheServiceInternal", "d0fc8d38-db80-4928-bf1c-b0085ddfa9dc"],
  ["nsICacheSession", "1dd7708c-de48-4ffe-b5aa-cd218c762887"],
  ["nsICacheVisitor", "f8c08c4b-d778-49d1-a59b-866fdc500d95"],
  [
    "nsIChannelWithDivertableParentListener",
    "c073d79f-2503-4dff-ba87-d3071f8b433b",
  ],
  ["nsICookieManager2", "daf0caa7-b431-4b4d-ba51-08c179bb9dfe"],
  ["nsICryptoFIPSInfo", "99e81922-7318-4431-b3aa-78b3cb4119bb"],
  ["nsICryptoHMAC", "8feb4c7c-1641-4a7b-bc6d-1964e2099497"],
  ["nsIDNSRegistrationListener", "e165e4be-abf4-4963-a66d-ed3ca116e5e4"],
  ["nsIDNSServiceDiscovery", "6487899b-beb1-455a-ba65-e4fd465066d7"],
  ["nsIDNSServiceDiscoveryListener", "3025b7f2-97bb-435b-b43d-26731b3f5fc4"],
  ["nsIDNSServiceInfo", "670ed0f9-2fa5-4544-bf1e-ea58ac179374"],
  ["nsIDNSServiceResolveListener", "24ee6408-648e-421d-accf-c6e5adeccf97"],
  ["nsIDivertableChannel", "7a9bf52d-f828-4b31-b8df-b40fdd37d007"],
  ["nsIExternalSharingAppService", "cf7d04e5-3892-482e-81bb-073dc1c83f76"],
  ["nsIExternalURLHandlerService", "56c5c7d3-6fd3-43f8-9429-4397e111453a"],
  ["nsIFTPChannel", "07f0d5cd-1fd5-4aa3-b6fc-665bdc5dbf9f"],
  ["nsIFTPChannelParentInternal", "87b58410-83cb-42a7-b57b-27c07ef828d7"],
  ["nsIFTPEventSink", "455d4234-0330-43d2-bbfb-99afbecbfeb0"],
  ["nsIFileStream", "82cf605a-8393-4550-83ab-43cd5578e006"],
  ["nsIHstsPrimingCallback", "eca6daca-3f2a-4a2a-b3bf-9f24f79bc999"],
  ["nsIHttpEventSink", "9475a6af-6352-4251-90f9-d65b1cd2ea15"],
  ["nsIHttpPushListener", "0d6ce59c-ad5d-4520-b4d3-09664868f279"],
  ["nsIIOService2", "52c5804b-0d3c-4d4f-8654-1c36fd310e69"],
  ["nsINetworkPredictor", "acc88e7c-3f39-42c7-ac31-6377c2c3d73e"],
  ["nsINetworkPredictorVerifier", "2e43bb32-dabf-4494-9f90-2b3195b1c73d"],
  ["nsINetworkProperties", "0af94dec-7ffc-4301-8937-766c214ac688"],
  ["nsIOfflineCacheUpdate", "6e3e26ea-45b2-4db7-9e4a-93b965679298"],
  ["nsIOfflineCacheUpdateObserver", "47360d57-8ef4-4a5d-8865-1a27a739ad1a"],
  ["nsIOfflineCacheUpdateService", "44971e74-37e4-4140-8677-a4cf213a3f4b"],
  ["nsIPartialFileInputStream", "3ce03a2f-97f7-4375-b6bb-1788a60cad3b"],
  ["nsISOCKSSocketInfo", "d5c0d1f9-22d7-47dc-bf91-d9ac6e1251a6"],
  ["nsISSLSocketControl", "418265c8-654e-4fbb-ba62-4eed27de1f03"],
  ["nsISearchEngine", "620bd920-0491-48c8-99a8-d6047e64802d"],
  ["nsISearchInstallCallback", "9fc39136-f08b-46d3-b232-96f4b7b0e235"],
  ["nsISearchParseSubmissionResult", "0dc93e51-a7bf-4a16-862d-4b3469ff6206"],
  ["nsISearchSubmission", "5799251f-5b55-4df7-a9e7-0c27812c469a"],
  ["nsISecurityEventSink", "a71aee68-dd38-4736-bd79-035fea1a1ec6"],
  ["nsISecurityInfoProvider", "b8cc9126-9319-4415-afd9-b82220d453ed"],
  ["nsIStreamingProtocolController", "4ce040f0-c50d-461f-94e2-af5a77fe13a5"],
  [
    "nsIStreamingProtocolControllerService",
    "94838530-8627-11e2-9e96-0800200c9a66",
  ],
  ["nsIStreamingProtocolListener", "c4f6b660-892e-11e2-9e96-0800200c9a66"],
  ["nsIStreamingProtocolMetaData", "294adb30-856c-11e2-9e96-0800200c9a66"],
  ["nsIURIWithPrincipal", "626a5c0c-bfd8-4531-8b47-a8451b0daa33"],
  ["nsIUnicharStreamLoader", "afb62060-37c7-4713-8a84-4a0c1199ba5c"],
  ["nsIUnicharStreamLoaderObserver", "c2982b39-2e48-429e-92b7-99348a1633c5"],
  ["nsIWyciwygChannel", "8b8f3341-46da-40f5-a16f-41a91f5d25dd"],
  ["nsPILoadGroupInternal", "6ef2f8ac-9584-48f3-957a-0c94fff0c8c7"],
];

const NOT_SCRIPTABLE = [
  "nsIDNSListenerProxy",
  "nsIDeprecationWarner",
  "nsIURIWithBlobImpl",
];

add_task(function test_iids() {
  for (const [name, iid] of SCRIPTABLE) {
    Assert.ok(name in Ci, `${name} is in Ci`);
    Assert.equal(Ci[name].number.toLowerCase(), `{${iid}}`, `${name} IID`);
  }
});

add_task(function test_non_scriptable() {
  for (const name of NOT_SCRIPTABLE) {
    Assert.ok(!(name in Ci), `${name} is not scriptable`);
  }
});

add_task(function test_renamed_iids_moved() {
  // 153 reused two 52 IIDs for its renamed interfaces; they have their own now.
  Assert.notEqual(
    Ci.nsITLSSocketControl.number,
    Ci.nsISSLSocketControl.number
  );
  Assert.notEqual(
    Ci.nsIFileRandomAccessStream.number,
    Ci.nsIFileStream.number
  );
});

add_task(function test_cache_constants() {
  Assert.equal(Ci.nsICache.ACCESS_READ_WRITE, 3);
  Assert.equal(Ci.nsICache.STORE_OFFLINE, 4);
  Assert.equal(Ci.nsICacheEntryDescriptor.number.length, 38);
});
