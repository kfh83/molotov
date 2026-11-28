/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

"use strict";

// nsIWebVTTParserWrapper is declared as in Firefox 52 (convertCueToDOMTree
// returns nsIDOMHTMLElement, no cancel()); nsIWebVTTParserWrapper153 is the
// later declaration. The JS component implements both.

const CONTRACTID = "@mozilla.org/webvttParserWrapper;1";

// loadParser takes a mozIDOMWindow (in 52 as later), a builtinclass
// interface, so the parser needs a real window rather than a JS stand-in.
let windowlessBrowser = Services.appShell.createWindowlessBrowser(true);
registerCleanupFunction(() => windowlessBrowser.close());
let window = windowlessBrowser.document.defaultView;

const VTT = "WEBVTT\n\n00:00.000 --> 00:01.000\nfirst\n\n";
const VTT2 = "00:01.000 --> 00:02.000\nsecond\n\n";

add_task(function test_iids() {
  Assert.equal(
    Ci.nsIWebVTTParserWrapper.number,
    "{8dfe016e-1701-4618-9f5e-9a6154e853f0}"
  );
  Assert.ok(Ci.nsIWebVTTParserWrapper153);
  Assert.notEqual(
    Ci.nsIWebVTTParserWrapper153.number,
    Ci.nsIWebVTTParserWrapper.number
  );
});

add_task(function test_component() {
  let wrapper = Cc[CONTRACTID].createInstance(Ci.nsIWebVTTParserWrapper);
  Assert.ok(wrapper instanceof Ci.nsIWebVTTParserWrapper);
  Assert.ok(wrapper instanceof Ci.nsIWebVTTParserWrapper153);
  Assert.equal(
    wrapper.QueryInterface(Ci.nsIWebVTTParserWrapper153),
    wrapper,
    "one object answers both interfaces"
  );

  // The members both interfaces share.
  let cues = 0;
  wrapper.loadParser(window);
  wrapper.watch({
    onCue() {
      cues++;
    },
    onRegion() {},
    onParsingError() {},
  });
  wrapper.parse(VTT);
  wrapper.flush();
  Assert.equal(cues, 1, "the 52 members parse cues");

  // The later cancel() stops notifications.
  let wrapper153 = Cc[CONTRACTID].createInstance(
    Ci.nsIWebVTTParserWrapper153
  );
  let cues153 = 0;
  wrapper153.loadParser(window);
  wrapper153.watch({
    onCue() {
      cues153++;
    },
    onRegion() {},
    onParsingError() {},
  });
  wrapper153.parse(VTT);
  wrapper153.cancel();
  wrapper153.parse(VTT2);
  wrapper153.flush();
  Assert.ok(cues153 <= 1, "no cue is reported after cancel()");
});
