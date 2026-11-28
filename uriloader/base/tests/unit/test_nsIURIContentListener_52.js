/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

// nsIURIContentListener is declared as in Firefox 52, with onStartURIOpen;
// the later declaration (without it) is nsIURIContentListener153. nsIURILoader
// is the 52 declaration; nsIURILoader153 derives from it and adds
// IS_OBJECT_EMBED.

const { NetUtil } = ChromeUtils.importESModule(
  "resource://gre/modules/NetUtil.sys.mjs"
);

function newChannel() {
  return NetUtil.newChannel({
    uri: "data:text/plain,hello",
    loadUsingSystemPrincipal: true,
  });
}

function windowContext(listener) {
  return {
    getInterface(iid) {
      if (iid.equals(Ci.nsIURIContentListener)) {
        return listener;
      }
      throw Components.Exception("", Cr.NS_ERROR_NO_INTERFACE);
    },
    QueryInterface: ChromeUtils.generateQI(["nsIInterfaceRequestor"]),
  };
}

function contentListener(abort, opened) {
  return {
    onStartURIOpen(uri) {
      opened.push(uri.spec);
      return abort;
    },
    doContent() {
      return false;
    },
    isPreferred() {
      return false;
    },
    canHandleContent() {
      return false;
    },
    loadCookie: null,
    parentContentListener: null,
    QueryInterface: ChromeUtils.generateQI([
      "nsIURIContentListener",
      "nsISupportsWeakReference",
    ]),
  };
}

add_task(function test_iids_and_constants() {
  Assert.equal(
    Ci.nsIURIContentListener.number,
    "{10a28f38-32e8-4c63-8aa1-12eaaebc369a}"
  );
  Assert.notEqual(
    Ci.nsIURIContentListener153.number,
    Ci.nsIURIContentListener.number
  );
  Assert.equal(Ci.nsIURILoader.number, "{8762c4e7-be35-4958-9b81-a05685bb516d}");
  Assert.notEqual(Ci.nsIURILoader153.number, Ci.nsIURILoader.number);
  Assert.equal(Ci.nsIURILoader.IS_OBJECT_EMBED, undefined);
  Assert.equal(Ci.nsIURILoader153.IS_OBJECT_EMBED, 4);
  Assert.equal(Ci.nsIURILoader153.DONT_RETARGET, 2);

  const loader = Cc["@mozilla.org/uriloader;1"].getService(Ci.nsIURILoader);
  Assert.ok(loader.QueryInterface(Ci.nsIURILoader153));
});

add_task(function test_docshell_listener() {
  const browser = Services.appShell.createWindowlessBrowser(false);
  try {
    const docShellListener = browser.docShell
      .QueryInterface(Ci.nsIInterfaceRequestor)
      .getInterface(Ci.nsIURIContentListener);
    Assert.ok("onStartURIOpen" in docShellListener);

    const uri = NetUtil.newURI("http://example.com/");
    Assert.equal(docShellListener.onStartURIOpen(uri), false);

    // 52 semantics: the docshell listener asks its parent listener.
    const opened = [];
    const parent = contentListener(true, opened);
    docShellListener.parentContentListener = parent;
    Assert.equal(docShellListener.onStartURIOpen(uri), true);
    Assert.deepEqual(opened, ["http://example.com/"]);
    docShellListener.parentContentListener = null;

    const listener153 = docShellListener.QueryInterface(
      Ci.nsIURIContentListener153
    );
    Assert.ok("canHandleContent" in listener153);
    Assert.equal(listener153.parentContentListener, null);
  } finally {
    browser.close();
  }
});

add_task(function test_open_channel_asks_onStartURIOpen() {
  const loader = Cc["@mozilla.org/uriloader;1"].getService(Ci.nsIURILoader);

  // A listener that aborts in onStartURIOpen refuses the load immediately.
  const opened = [];
  Assert.throws(
    () =>
      loader.openChannel(
        newChannel(),
        0,
        windowContext(contentListener(true, opened))
      ),
    // NS_ERROR_WONT_HANDLE_CONTENT. Components.results and exception
    // messages only know the codes in js/xpconnect/src/xpc.msg, which lacks
    // this one (in 52 as well), so match the number.
    e => e.result == 0x805d0001
  );
  Assert.deepEqual(opened, ["data:text/plain,hello"]);

  // One that lets it continue gets a stream listener back.
  opened.length = 0;
  const streamListener = loader.openChannel(
    newChannel(),
    0,
    windowContext(contentListener(false, opened))
  );
  Assert.ok(streamListener);
  Assert.deepEqual(opened, ["data:text/plain,hello"]);
});
