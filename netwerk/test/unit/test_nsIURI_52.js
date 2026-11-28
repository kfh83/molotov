/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

"use strict";

// The 52 nsIURI family beside nsIURI153 and the 52 nsIMutable model: a URI
// script receives as its only reference is mutable until native code
// receives it.

function frozen(uri) {
  return !uri.QueryInterface(Ci.nsIMutable).mutable;
}

add_task(function test_iids_and_members() {
  Assert.equal(Ci.nsIURI.number, "{92073a54-6d78-4f30-913a-b871813208c6}");
  Assert.equal(Ci.nsIURL.number, "{86adcd89-0b70-47a2-b0fe-5bb2c5f37e31}");
  Assert.equal(Ci.nsIFileURL.number, "{e91ac988-27c2-448b-b1a1-3822e1ef1987}");
  Assert.equal(
    Ci.nsIStandardURL.number,
    "{babd6cca-ebe7-4329-967c-d6b9e33caa81}"
  );
  Assert.equal(Ci.nsIMutable.number, "{321578d0-03c1-4d95-8821-021ac612d18d}");
  Assert.equal(
    Ci.nsIURIWithQuery.number,
    "{367510ee-8556-435a-8f99-b5fd357e08cc}"
  );
  // A fresh wrapper exposes the 52 members first and the 153 ones through
  // class info.
  let uri = Services.io.newURI("http://example.com/");
  for (let name of ["clone", "cloneIgnoringRef", "cloneWithNewRef", "path"]) {
    Assert.equal(typeof uri[name] === "undefined", false, name);
  }
  Assert.equal(typeof uri.mutate, "function");
  Assert.equal(typeof uri.QueryInterface(Ci.nsIMutable).mutable, "boolean");
});

add_task(function test_fresh_uri_is_mutable() {
  let uri = Services.io.newURI("http://example.com/a/b.html?q#r");
  Assert.ok(uri instanceof Ci.nsIURI);
  Assert.ok(uri instanceof Ci.nsIURI153);
  Assert.ok(!frozen(uri));
  uri.host = "example.org";
  uri.port = 8080;
  uri.path = "/c/d.txt?x=1#y";
  uri.ref = "z";
  Assert.equal(uri.spec, "http://example.org:8080/c/d.txt?x=1#z");
  uri.QueryInterface(Ci.nsIURL).fileName = "e.js";
  Assert.equal(uri.filePath, "/c/e.js");
  uri.spec = "https://user:pass@example.net/";
  Assert.equal(uri.scheme, "https");
  Assert.equal(uri.username, "user");
  Assert.equal(uri.originCharset, "");
  // 153 accessors on the same wrapper.
  Assert.equal(uri.pathQueryRef, "/");
  Assert.ok(uri.hasUserPass);
});

add_task(function test_native_store_freezes() {
  let uri = Services.io.newURI("http://example.com/");
  let chan = NetUtil.newChannel({ uri, loadUsingSystemPrincipal: true });
  Assert.ok(frozen(uri));
  Assert.throws(() => {
    uri.host = "example.org";
  }, /NS_ERROR_ABORT/);
  Assert.equal(uri.spec, "http://example.com/");

  // A URI from a native getter is frozen.
  Assert.ok(frozen(chan.URI));
  Assert.throws(() => {
    chan.URI.spec = "http://example.org/";
  }, /NS_ERROR_ABORT/);

  // Setting mutable back to true is refused.
  Assert.throws(() => {
    uri.QueryInterface(Ci.nsIMutable).mutable = true;
  }, /NS_ERROR_ILLEGAL_VALUE/);

  // A clone of a frozen URI is mutable.
  let copy = uri.clone();
  Assert.ok(!frozen(copy));
  copy.host = "example.org";
  Assert.equal(copy.spec, "http://example.org/");
  Assert.equal(uri.spec, "http://example.com/");
  let noRef = Services.io.newURI("http://example.com/#a").cloneIgnoringRef();
  Assert.ok(!frozen(noRef));
  Assert.equal(noRef.spec, "http://example.com/");
});

add_task(function test_other_native_receivers_freeze() {
  let a = Services.io.newURI("http://example.com/");
  let b = Services.io.newURI("http://example.com/");
  // Passing b to a native method freezes b, not a.
  Assert.ok(a.equals(b));
  Assert.ok(frozen(b));
  Assert.ok(!frozen(a));

  // Storing in an nsIVariant / array is a native store.
  let arr = Cc["@mozilla.org/array;1"].createInstance(Ci.nsIMutableArray);
  arr.appendElement(a, false);
  Assert.ok(frozen(a));

  // mutable = false freezes from script.
  let c = Services.io.newURI("http://example.com/");
  c.QueryInterface(Ci.nsIMutable).mutable = false;
  Assert.ok(frozen(c));
});

add_task(function test_52_contracts() {
  let simple = Cc["@mozilla.org/network/simple-uri;1"].createInstance(
    Ci.nsIURI
  );
  simple.spec = "foo:bar";
  Assert.equal(simple.spec, "foo:bar");
  simple.QueryInterface(Ci.nsIURIWithQuery).query = "q";
  Assert.equal(simple.spec, "foo:bar?q");

  let std = Cc["@mozilla.org/network/standard-url;1"].createInstance(
    Ci.nsIStandardURL
  );
  std.init(Ci.nsIStandardURL.URLTYPE_STANDARD, 80, "http://a.b/c", null, null);
  std.QueryInterface(Ci.nsIURI).host = "d.e";
  Assert.equal(std.QueryInterface(Ci.nsIURI).spec, "http://d.e/c");
});

add_task(function test_each_kind_sets_spec() {
  for (let spec of [
    "http://example.com/",
    "about:blank#x",
    "data:text/plain,hi",
    "jar:file:///tmp/a.zip!/b.txt",
    "view-source:http://example.com/",
  ]) {
    let uri = Services.io.newURI(spec);
    Assert.ok(!frozen(uri), spec);
    uri.ref = "changed";
    Assert.ok(uri.spec.endsWith("changed") || uri.spec == spec, spec);
  }

  // As on 52, moz-icon URIs are mutable but have no ref to set.
  let icon = Services.io.newURI("moz-icon://foo.html?size=16");
  Assert.ok(!frozen(icon));
  Assert.throws(() => {
    icon.ref = "changed";
  }, /NS_ERROR_FAILURE/);
  icon.spec = "moz-icon://bar.html?size=32";
  Assert.equal(icon.spec, "moz-icon://bar.html?size=32");
});

add_task(function test_153_mutator_still_works() {
  let uri = Services.io.newURI("http://example.com/");
  let other = uri.mutate().setHost("example.org").finalize();
  Assert.equal(other.spec, "http://example.org/");
  Assert.equal(uri.spec, "http://example.com/");
  // Results of the 153 mutator that native code produced and still hands out
  // only to script are fresh too.
  Assert.ok(other instanceof Ci.nsIURL);
  let std = Cc["@mozilla.org/network/standard-url-mutator;1"]
    .createInstance(Ci.nsIStandardURLMutator)
    .init(Ci.nsIStandardURL.URLTYPE_STANDARD, 80, "http://x.y/", null, null)
    .finalize();
  Assert.equal(std.spec, "http://x.y/");
});

add_task(function test_js_implemented_uri_refused() {
  let fake = {
    QueryInterface: ChromeUtils.generateQI(["nsIURI"]),
    spec: "http://fake/",
  };
  // Native code never receives a script-implemented URI: converting the
  // argument fails.
  Assert.throws(
    () => NetUtil.newChannel({ uri: fake, loadUsingSystemPrincipal: true }),
    /Failure arg 0 \[nsIIOService153\.newChannelFromURI153\]/
  );
  Assert.throws(
    () => Services.io.newChannelFromURI2(
      fake,
      null,
      Services.scriptSecurityManager.getSystemPrincipal(),
      null,
      Ci.nsILoadInfo.SEC_ALLOW_CROSS_ORIGIN_DATA_IS_NULL,
      Ci.nsIContentPolicy.TYPE_OTHER
    ),
    /Failure arg 0 \[nsIIOService\.newChannelFromURI2\]/
  );
});
