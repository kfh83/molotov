/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

"use strict";

// Firefox 52's nsITextInputProcessor, nsITextInputProcessorNotification and
// nsIStructuredCloneContainer beside their 153 twins.

add_task(function test_text_input_processor() {
  Assert.equal(
    Ci.nsITextInputProcessor.number,
    "{47ae2181-2e98-4d58-84a2-b8db6764ce9a}"
  );
  Assert.equal(
    Ci.nsITextInputProcessorNotification.number,
    "{c0ce1add-82bb-45ab-b99a-42cfba7fd5d7}"
  );
  Assert.notEqual(
    Ci.nsITextInputProcessor153.number,
    Ci.nsITextInputProcessor.number
  );
  Assert.notEqual(
    Ci.nsITextInputProcessorNotification153.number,
    Ci.nsITextInputProcessorNotification.number
  );

  // 153-only constants.
  Assert.equal(
    Ci.nsITextInputProcessor.KEY_DONT_MARK_KEYDOWN_AS_PROCESSED,
    undefined
  );
  Assert.equal(
    Ci.nsITextInputProcessor153.KEY_DONT_MARK_KEYDOWN_AS_PROCESSED,
    0x40
  );

  let tip = Cc["@mozilla.org/text-input-processor;1"].createInstance(
    Ci.nsITextInputProcessor
  );
  Assert.ok(tip instanceof Ci.nsITextInputProcessor153);
  Assert.equal(typeof tip.startComposition, "function");
  Assert.equal(typeof tip.startComposition153, "function");
  Assert.equal(typeof tip.insertTextWithKeyPress, "function");
  Assert.ok(!tip.hasComposition);
});

add_task(function test_structured_clone_container() {
  Assert.equal(
    Ci.nsIStructuredCloneContainer.number,
    "{c664aae7-0d67-4155-a2dd-a3861778626f}"
  );
  let scc = Cc[
    "@mozilla.org/docshell/structured-clone-container;1"
  ].createInstance(Ci.nsIStructuredCloneContainer);
  Assert.equal(typeof scc.deserializeToVariant, "function");
  Assert.ok(scc instanceof Ci.nsIStructuredCloneContainer153);

  // An empty container has nothing to deserialize, as in 52.
  Assert.throws(() => scc.deserializeToVariant(), /NS_ERROR_FAILURE/);
});
