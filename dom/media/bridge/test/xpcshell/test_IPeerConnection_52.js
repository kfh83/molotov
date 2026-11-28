/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

"use strict";

// IPeerConnection carries the Firefox 52 constants; IPeerConnection153 is the
// later declaration.

add_task(function test_constants() {
  Assert.equal(
    Ci.IPeerConnection.number,
    "{14afc8e7-e421-4d0c-99a5-69308d871481}"
  );
  Assert.notEqual(Ci.IPeerConnection153.number, Ci.IPeerConnection.number);

  // 52 error constants.
  Assert.equal(Ci.IPeerConnection.kInternalError, 9);
  Assert.equal(Ci.IPeerConnection.kMaxErrorType, 9);
  Assert.equal(Ci.IPeerConnection.kTypeError, undefined);
  Assert.equal(Ci.IPeerConnection.kOperationError, undefined);

  // Later error constants.
  Assert.equal(Ci.IPeerConnection153.kInternalError, 9);
  Assert.equal(Ci.IPeerConnection153.kTypeError, 10);
  Assert.equal(Ci.IPeerConnection153.kOperationError, 11);
  Assert.equal(Ci.IPeerConnection153.kMaxErrorType, 11);

  // Constants both declare alike.
  for (let name of [
    "kHintAudio",
    "kHintVideo",
    "kActionNone",
    "kActionOffer",
    "kActionAnswer",
    "kActionPRAnswer",
    "kActionRollback",
    "kIceGathering",
    "kIceWaiting",
    "kIceChecking",
    "kIceConnected",
    "kIceFailed",
    "kNew",
    "kNegotiating",
    "kActive",
    "kClosing",
    "kClosed",
    "kDataChannelReliable",
    "kDataChannelPartialReliableRexmit",
    "kDataChannelPartialReliableTimed",
    "kNoError",
    "kInvalidCandidate",
    "kInvalidMediastreamTrack",
    "kInvalidState",
    "kInvalidSessionDescription",
    "kIncompatibleSessionDescription",
    "kIncompatibleMediaStreamTrack",
  ]) {
    Assert.equal(typeof Ci.IPeerConnection[name], "number", name);
    Assert.equal(Ci.IPeerConnection[name], Ci.IPeerConnection153[name], name);
  }
});
