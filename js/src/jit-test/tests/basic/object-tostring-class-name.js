// Firefox 52's Object.prototype.toString fallback: objects with neither a
// builtin tag nor a string @@toStringTag show their class name.

const toString = Object.prototype.toString;

assertEq(toString.call(newGlobal()), "[object global]");
assertEq(toString.call(newGlobal({ newCompartment: true })), "[object global]");

// Builtin prototypes that were plain objects in 52.
for (const proto of [
  RegExp.prototype,
  Date.prototype,
  Error.prototype,
  TypeError.prototype,
]) {
  assertEq(toString.call(proto), "[object Object]");
}

// Prototypes 52 gave their own classes.
assertEq(toString.call(Uint8Array.prototype), "[object Uint8ArrayPrototype]");
assertEq(toString.call(Float64Array.prototype), "[object Float64ArrayPrototype]");
assertEq(toString.call(Object.getPrototypeOf(Int8Array.prototype)), "[object ???]");
delete DataView.prototype[Symbol.toStringTag];
assertEq(toString.call(DataView.prototype), "[object DataViewPrototype]");
delete Promise.prototype[Symbol.toStringTag];
assertEq(toString.call(Promise.prototype), "[object PromiseProto]");

// Builtin tags and @@toStringTag are unchanged, also when hot.
for (let i = 0; i < 2000; i++) {
  assertEq(toString.call({}), "[object Object]");
  assertEq(toString.call([]), "[object Array]");
  assertEq(toString.call(() => 0), "[object Function]");
  assertEq(toString.call(new Map()), "[object Map]");
  assertEq(toString.call({ [Symbol.toStringTag]: "Tagged" }), "[object Tagged]");
  assertEq(toString.call(new Proxy({}, {})), "[object Object]");
}
