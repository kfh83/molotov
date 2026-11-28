/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

"use strict";

// Firefox 52's message manager interfaces (nsIMessageManager.idl) beside the
// later nsIMessageSender153.  The message managers are WebIDL objects: script
// calls them through MessageManager.webidl; the XPCOM interfaces they answer
// follow 52's rules.

add_task(function test_iids() {
  const iids = {
    nsIMessageListener: "{2b44eb57-a9c6-4773-9a1e-fe0818739a4c}",
    nsIMessageListenerManager: "{b949bfec-bb7d-47bc-b387-ac6a9b655072}",
    nsIMessageSender: "{bb5d79e4-e73c-45e7-9651-4d718f4b994c}",
    nsIMessageBroadcaster: "{4d7d62ad-4725-4f39-86cf-8fb22bf9c1d8}",
    nsISyncMessageSender: "{0e602c9e-1977-422a-a8e4-fe0d4a4f78d0}",
    nsIMessageManagerGlobal: "{13f3555f-769e-44ea-b607-5239230c3162}",
    nsIContentFrameMessageManager: "{694e367c-aa25-4446-8499-2c527c4bd838}",
    nsIContentProcessMessageManager: "{6d12e467-2446-46db-9965-e4e93cb87ca5}",
    nsIFrameScriptLoader: "{bf61446b-ba24-4b1d-88c7-4f94724b9ce1}",
    nsIProcessScriptLoader: "{7e1e1a20-b24f-11e4-ab27-0800200c9a66}",
    nsIGlobalProcessScriptLoader: "{5b390753-abb3-49b0-ae3b-b803dab58144}",
    nsIProcessChecker: "{637e8538-4f8f-4a3d-8510-e74386233e19}",
  };
  for (let [name, iid] of Object.entries(iids)) {
    Assert.equal(Ci[name].number, iid, name);
  }
  Assert.notEqual(Ci.nsIMessageSender153.number, Ci.nsIMessageSender.number);
});

add_task(function test_global_message_manager() {
  let gmm = Cc["@mozilla.org/globalmessagemanager;1"].getService();
  Assert.ok(gmm instanceof Ci.nsIMessageListenerManager);
  Assert.ok(gmm instanceof Ci.nsIMessageBroadcaster);
  Assert.ok(gmm instanceof Ci.nsIFrameScriptLoader);
  Assert.ok(!(gmm instanceof Ci.nsIMessageSender));
  Assert.ok(!(gmm instanceof Ci.nsIMessageSender153));
  Assert.ok(!(gmm instanceof Ci.nsIProcessScriptLoader));
});

add_task(function test_parent_process_message_manager() {
  let ppmm = Cc["@mozilla.org/parentprocessmessagemanager;1"].getService();
  Assert.ok(ppmm instanceof Ci.nsIMessageBroadcaster);
  Assert.ok(ppmm instanceof Ci.nsIProcessScriptLoader);
  Assert.ok(ppmm instanceof Ci.nsIGlobalProcessScriptLoader);
  Assert.ok(!(ppmm instanceof Ci.nsIFrameScriptLoader));
  Assert.equal(typeof ppmm.initialProcessData, "object");
});

add_task(async function test_child_process_message_manager() {
  let cpmm = Cc["@mozilla.org/childprocessmessagemanager;1"].getService();
  Assert.ok(cpmm instanceof Ci.nsIMessageSender);
  Assert.ok(cpmm instanceof Ci.nsISyncMessageSender);
  Assert.ok(cpmm instanceof Ci.nsIMessageSender153);
  Assert.ok(!(cpmm instanceof Ci.nsIMessageBroadcaster));
  Assert.ok(!(cpmm instanceof Ci.nsIProcessChecker));

  // The same-process parent side receives what the 52-style child sends.
  let ppmm = Cc["@mozilla.org/parentprocessmessagemanager;1"].getService();
  let received = new Promise(resolve => {
    let listener = {
      receiveMessage(msg) {
        ppmm.removeMessageListener("Test52:Ping", listener);
        resolve(msg.data);
      },
    };
    ppmm.addMessageListener("Test52:Ping", listener);
  });
  cpmm.sendAsyncMessage("Test52:Ping", { value: 52 });
  Assert.deepEqual(await received, { value: 52 });
});
