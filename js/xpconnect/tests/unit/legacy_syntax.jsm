var EXPORTED_SYMBOLS = ["counter", "evens", "classify"];

function counter(n) {
  for (let i = 0; i < n; i++) {
    yield i;
  }
}

function evens(list) {
  return [for (x of list) if (x % 2 == 0) x];
}

function classify(value) {
  try {
    throw value;
  } catch (e if typeof e == "number") {
    return "number";
  } catch (e) {
    return "other";
  }
}
