// As in Firefox 52, Object.prototype.toString shows the class name of objects
// with neither a builtin tag nor a string @@toStringTag.

function run_test() {
  const reuse = Services.prefs.getBoolPref("jsloader.reuseGlobal", false);
  const scope = Cu.import("resource://test/classname_scope.jsm");
  Assert.equal(
    Object.prototype.toString.call(scope),
    reuse ? "[object FakeBackstagePass]" : "[object BackstagePass]"
  );

  Assert.equal(Object.prototype.toString.call({}), "[object Object]");
  Assert.equal(Object.prototype.toString.call([]), "[object Array]");
  Assert.equal(
    Object.prototype.toString.call(function () {}),
    "[object Function]"
  );
}
