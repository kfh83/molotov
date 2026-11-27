/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

function GeneratorNext(val) {
  // The IsSuspendedGenerator call below is not necessary for correctness.
  // It's a performance optimization to check for the common case with a
  // single call. It's also inlined in Baseline.

  if (!IsSuspendedGenerator(this)) {
    if (!IsObject(this) || !IsGeneratorObject(this)) {
      return callFunction(
        CallGeneratorMethodIfWrapped,
        this,
        val,
        "GeneratorNext"
      );
    }

    if (GeneratorObjectIsClosed(this)) {
      return { value: undefined, done: true };
    }

    if (GeneratorIsRunning(this)) {
      ThrowTypeError(JSMSG_NESTING_GENERATOR);
    }
  }

  try {
    return resumeGenerator(this, val, "next");
  } catch (e) {
    if (!GeneratorObjectIsClosed(this)) {
      GeneratorSetClosed(this);
    }
    throw e;
  }
}

function GeneratorThrow(val) {
  if (!IsSuspendedGenerator(this)) {
    if (!IsObject(this) || !IsGeneratorObject(this)) {
      return callFunction(
        CallGeneratorMethodIfWrapped,
        this,
        val,
        "GeneratorThrow"
      );
    }

    if (GeneratorObjectIsClosed(this)) {
      throw val;
    }

    if (GeneratorIsRunning(this)) {
      ThrowTypeError(JSMSG_NESTING_GENERATOR);
    }
  }

  try {
    return resumeGenerator(this, val, "throw");
  } catch (e) {
    if (!GeneratorObjectIsClosed(this)) {
      GeneratorSetClosed(this);
    }
    throw e;
  }
}

function GeneratorReturn(val) {
  if (!IsSuspendedGenerator(this)) {
    if (!IsObject(this) || !IsGeneratorObject(this)) {
      return callFunction(
        CallGeneratorMethodIfWrapped,
        this,
        val,
        "GeneratorReturn"
      );
    }

    if (GeneratorObjectIsClosed(this)) {
      return { value: val, done: true };
    }

    if (GeneratorIsRunning(this)) {
      ThrowTypeError(JSMSG_NESTING_GENERATOR);
    }
  }

  try {
    var rval = { value: val, done: true };
    return resumeGenerator(this, rval, "return");
  } catch (e) {
    if (!GeneratorObjectIsClosed(this)) {
      GeneratorSetClosed(this);
    }
    throw e;
  }
}

function InterpretGeneratorResume(gen, val, kind) {
  // If we want to resume a generator in the interpreter, the script containing
  // the resumeGenerator/JSOp::Resume also has to run in the interpreter. The
  // forceInterpreter() call below compiles to a bytecode op that prevents us
  // from JITing this script.
  forceInterpreter();
  if (kind === "next") {
    return resumeGenerator(gen, val, "next");
  }
  if (kind === "throw") {
    return resumeGenerator(gen, val, "throw");
  }
  assert(kind === "return", "Invalid resume kind");
  return resumeGenerator(gen, val, "return");
}

// Firefox 52 legacy generators (CompileOptions::legacyChromeSyntax), ported
// from 52's builtin/Generator.js. They are GeneratorObjects whose methods
// return the yielded value itself and throw StopIteration when done.
function LegacyGeneratorNext(val) {
  if (!IsObject(this) || !IsGeneratorObject(this)) {
    return callFunction(
      CallGeneratorMethodIfWrapped,
      this,
      val,
      "LegacyGeneratorNext"
    );
  }

  if (GeneratorObjectIsClosed(this)) {
    ThrowStopIteration();
  }

  if (GeneratorIsRunning(this)) {
    ThrowTypeError(JSMSG_NESTING_GENERATOR);
  }

  var result;
  try {
    result = resumeGenerator(this, val, "next");
  } catch (e) {
    if (!GeneratorObjectIsClosed(this)) {
      GeneratorSetClosed(this);
    }
    throw e;
  }
  if (result.done) {
    ThrowStopIteration();
  }
  return result.value;
}
SetCanonicalName(LegacyGeneratorNext, "next");

function LegacyGeneratorThrow(val) {
  if (!IsObject(this) || !IsGeneratorObject(this)) {
    return callFunction(
      CallGeneratorMethodIfWrapped,
      this,
      val,
      "LegacyGeneratorThrow"
    );
  }

  if (GeneratorObjectIsClosed(this)) {
    throw val;
  }

  if (GeneratorIsRunning(this)) {
    ThrowTypeError(JSMSG_NESTING_GENERATOR);
  }

  var result;
  try {
    result = resumeGenerator(this, val, "throw");
  } catch (e) {
    if (!GeneratorObjectIsClosed(this)) {
      GeneratorSetClosed(this);
    }
    throw e;
  }
  if (result.done) {
    ThrowStopIteration();
  }
  return result.value;
}

function LegacyGeneratorClose() {
  if (!IsObject(this) || !IsGeneratorObject(this)) {
    return callFunction(
      CallGeneratorMethodIfWrapped,
      this,
      "LegacyGeneratorClose"
    );
  }

  if (GeneratorObjectIsClosed(this)) {
    return;
  }

  if (GeneratorIsRunning(this)) {
    ThrowTypeError(JSMSG_NESTING_GENERATOR);
  }

  var result;
  try {
    result = resumeGenerator(this, { value: undefined, done: true }, "return");
  } catch (e) {
    if (!GeneratorObjectIsClosed(this)) {
      GeneratorSetClosed(this);
    }
    throw e;
  }
  if (!result.done) {
    GeneratorSetClosed(this);
    ThrowTypeError(JSMSG_BAD_GENERATOR_YIELD, "");
  }
}

// for-of over a legacy generator.
function LegacyGeneratorIteratorShim() {
  var generator = this;
  return {
    next(val) {
      return callFunction(GeneratorNext, generator, val);
    },
    throw(val) {
      return callFunction(GeneratorThrow, generator, val);
    },
    return(val) {
      return callFunction(GeneratorReturn, generator, val);
    },
  };
}

// Firefox 52 for-in and for each in legacyChromeSyntax scripts; see
// BytecodeEmitter::emitLegacyForIn. Like 52's GetIterator, a legacy generator
// is iterated by value and an object's __iterator__ (looked up on proxies only
// for each) supplies a legacy iterator; both are pulled lazily until
// StopIteration. Other objects enumerate keys, or values for each.
function* LegacyForIn(obj, forEach) {
  if (obj === undefined || obj === null) {
    return;
  }
  obj = ToObject(obj);

  var iter = null;
  if (IsLegacyGeneratorObject(obj) || IsLegacyIteratorObject(obj)) {
    iter = obj;
  } else if (forEach || !IsProxy(obj)) {
    var iteratorMethod = obj.__iterator__;
    if (IsObject(iteratorMethod)) {
      iter = callContentFunction(iteratorMethod, obj, !forEach);
      if (!IsObject(iter)) {
        ThrowTypeError(JSMSG_BAD_ITERATOR_RETURN, "object", "__iterator__");
      }
    }
  }

  if (iter === null) {
    for (var key in obj) {
      yield forEach ? obj[key] : key;
    }
    return;
  }

  var legacyGenerator = IsLegacyGeneratorObject(iter);
  try {
    while (true) {
      var value;
      try {
        value = legacyGenerator
          ? callFunction(LegacyGeneratorNext, iter)
          : callContentFunction(iter.next, iter);
      } catch (e) {
        if (IsStopIteration(e)) {
          return;
        }
        throw e;
      }
      yield value;
    }
  } finally {
    if (legacyGenerator) {
      callFunction(LegacyGeneratorClose, iter);
    }
  }
}

// for-of over an Iterator() object, as Firefox 52's
// Iterator.prototype[@@iterator].
function LegacyIteratorShim() {
  var iter = ToObject(this);
  return {
    next() {
      try {
        return { value: callContentFunction(iter.next, iter), done: false };
      } catch (e) {
        if (IsStopIteration(e)) {
          return { value: undefined, done: true };
        }
        throw e;
      }
    },
  };
}
