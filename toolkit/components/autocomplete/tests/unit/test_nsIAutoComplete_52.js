/* Any copyright is dedicated to the Public Domain.
 * http://creativecommons.org/publicdomain/zero/1.0/ */

"use strict";

// Firefox 52's autocomplete interfaces beside the later *153 twins.

const IIDS = {
  nsIAutoCompleteController: "{ff9f8465-204a-47a6-b3c9-0628b3856684}",
  nsIAutoCompleteInput: "{b068e70f-f82c-4c12-ad87-82e271c5c180}",
  nsIAutoCompleteObserver: "{8bd1dbbc-dcce-4007-9afa-b551eb687b61}",
  nsIAutoCompletePopup: "{bd3c2662-a988-41ab-8c94-c15ed0e6ac7d}",
  nsIAutoCompleteResult: "{9203c031-c4e7-4537-a4ec-81443d623d5a}",
  nsIAutoCompleteSimpleResult: "{23de9c96-becb-4d0d-a9bb-1d131ce361b5}",
  nsIAutoCompleteSimpleResultListener:
    "{004efdc5-1989-4874-8a7a-345bf2fa33af}",
};

add_task(function test_iids() {
  for (let [name, iid] of Object.entries(IIDS)) {
    Assert.equal(Ci[name].number, iid, name + " has its 52 IID");
    Assert.ok(Ci[name + "153"], name + "153 exists");
    Assert.notEqual(Ci[name + "153"].number, iid, name + "153 has its own IID");
  }
  Assert.equal(
    Ci.nsIAutoCompleteSearchDescriptor.number,
    "{4c3e7462-fbfb-4310-8f4b-239238392b75}"
  );
});

add_task(function test_constants() {
  // 52-only constants.
  Assert.equal(Ci.nsIAutoCompleteInput.TEXTVALUE_REASON_UNKNOWN, 0);
  Assert.equal(Ci.nsIAutoCompleteInput.TEXTVALUE_REASON_ENTERMATCH, 4);
  Assert.ok(!("TEXTVALUE_REASON_ENTERMATCH" in Ci.nsIAutoCompleteInput153));
  Assert.equal(
    Ci.nsIAutoCompleteSearchDescriptor.SEARCH_TYPE_DELAYED,
    0,
    "SEARCH_TYPE_DELAYED"
  );
  Assert.equal(Ci.nsIAutoCompleteSearchDescriptor.SEARCH_TYPE_IMMEDIATE, 1);
  // Shared constants.
  Assert.equal(
    Ci.nsIAutoCompleteController153.STATUS_NONE,
    Ci.nsIAutoCompleteController.STATUS_NONE
  );
  Assert.equal(
    Ci.nsIAutoCompleteResult153.RESULT_SUCCESS,
    Ci.nsIAutoCompleteResult.RESULT_SUCCESS
  );
});

add_task(function test_native_members() {
  let controller = Cc["@mozilla.org/autocomplete/controller;1"].createInstance(
    Ci.nsIAutoCompleteController
  );
  Assert.ok(controller instanceof Ci.nsIAutoCompleteController153);
  Assert.ok(controller instanceof Ci.nsIAutoCompleteObserver);
  Assert.ok(controller instanceof Ci.nsIAutoCompleteObserver153);
  // 52 members and the renamed 153 ones, side by side through class info.
  for (let name of [
    "handleEnter",
    "handleEnter153",
    "onUpdateSearchResult",
    "resetInternalState",
  ]) {
    Assert.equal(typeof controller[name], "function", name);
  }

  let result = Cc["@mozilla.org/autocomplete/simple-result;1"].createInstance(
    Ci.nsIAutoCompleteSimpleResult
  );
  Assert.ok(result instanceof Ci.nsIAutoCompleteSimpleResult153);
  Assert.ok(result instanceof Ci.nsIAutoCompleteResult153);
  for (let name of ["removeValueAt", "removeValueAt153", "removeMatchAt"]) {
    Assert.equal(typeof result[name], "function", name);
  }
});

add_task(function test_simple_result_listeners() {
  let result = Cc["@mozilla.org/autocomplete/simple-result;1"].createInstance(
    Ci.nsIAutoCompleteSimpleResult
  );
  result.appendMatch("a", "");
  result.appendMatch("b", "");
  result.appendMatch("c", "");

  let calls = [];
  // A 52 listener is told whether to remove from storage.
  result.setListener({
    QueryInterface: ChromeUtils.generateQI([
      "nsIAutoCompleteSimpleResultListener",
    ]),
    onValueRemoved(aResult, aValue, aRemoveFromDb) {
      calls.push([aValue, aRemoveFromDb]);
    },
  });
  // Needs both 52 arguments.
  Assert.throws(() => result.removeValueAt(0), /Not enough arguments/);
  result.removeValueAt(0, false);
  result.removeValueAt153(0);
  Assert.deepEqual(calls, [
    ["a", false],
    ["b", true],
  ]);

  // A listener implementing the 153 twin gets the 153 call.
  calls = [];
  result.appendMatch("d", "");
  result.setListener({
    QueryInterface: ChromeUtils.generateQI([
      "nsIAutoCompleteSimpleResultListener",
      "nsIAutoCompleteSimpleResultListener153",
    ]),
    onValueRemoved(...args) {
      calls.push(args.length);
    },
  });
  result.removeValueAt(0, false);
  Assert.deepEqual(calls, [2]);
  Assert.equal(result.matchCount, 1);
});

function Input52(aSearches) {
  this.searches = aSearches;
  this.reasons = [];
  this.accessed153 = [];
  this.entered = 0;
}
Input52.prototype = {
  minResultsForPopup: 0,
  timeout: 0,
  searchParam: "",
  textValue: "",
  disableAutoComplete: false,
  completeDefaultIndex: false,
  completeSelectedIndex: false,
  forceComplete: false,
  maxRows: 0,
  showCommentColumn: false,
  showImageColumn: false,
  selectionStart: 0,
  selectionEnd: 0,
  popupOpen: false,
  consumeRollupEvent: false,
  inPrivateContext: false,
  noRollupOnCaretMove: false,
  userContextId: 0,
  get searchCount() {
    return this.searches.length;
  },
  getSearchAt(aIndex) {
    return this.searches[aIndex];
  },
  setTextValueWithReason(aValue, aReason) {
    this.reasons.push(aReason);
    this.textValue = aValue;
  },
  selectTextRange() {},
  onSearchBegin() {},
  onSearchComplete() {},
  onTextEntered() {
    this.entered++;
    return false;
  },
  onTextReverted() {
    return false;
  },
  // 153-only members the controller must not reach on a 52 input.
  get popupElement() {
    this.accessed153.push("popupElement");
    return null;
  },
  get noRollupOnEmptySearch() {
    this.accessed153.push("noRollupOnEmptySearch");
    return false;
  },
  get invalidatePreviousResult() {
    this.accessed153.push("invalidatePreviousResult");
    return false;
  },
  onTextEntered153() {
    this.accessed153.push("onTextEntered153");
  },
  get popup() {
    if (!this._popup) {
      this._popup = {
        selectedIndex: -1,
        overrideValue: "",
        popupOpen: false,
        invalidate() {},
        selectBy() {},
        openAutocompletePopup() {},
        closePopup() {},
        QueryInterface: ChromeUtils.generateQI(["nsIAutoCompletePopup"]),
      };
    }
    return this._popup;
  },
  QueryInterface: ChromeUtils.generateQI(["nsIAutoCompleteInput"]),
};

function Result52(aValues) {
  this._values = aValues;
  this.removed = [];
}
Result52.prototype = {
  searchString: "",
  searchResult: Ci.nsIAutoCompleteResult.RESULT_SUCCESS,
  defaultIndex: -1,
  errorDescription: "",
  get matchCount() {
    return this._values.length;
  },
  getValueAt(aIndex) {
    return this._values[aIndex];
  },
  getLabelAt(aIndex) {
    return this._values[aIndex];
  },
  getCommentAt() {
    return "";
  },
  getStyleAt() {
    return "";
  },
  getImageAt() {
    return "";
  },
  getFinalCompleteValueAt(aIndex) {
    return this._values[aIndex];
  },
  removeValueAt(aIndex, aRemoveFromDb) {
    this.removed.push([this._values[aIndex], aRemoveFromDb]);
    this._values.splice(aIndex, 1);
  },
  QueryInterface: ChromeUtils.generateQI(["nsIAutoCompleteResult"]),
};

add_task(function test_52_input_and_result() {
  let result = new Result52(["hello", "help"]);
  let search = new AutoCompleteSearchBase("test-52-search", result);
  registerAutoCompleteSearch(search);

  let controller = Cc["@mozilla.org/autocomplete/controller;1"].createInstance(
    Ci.nsIAutoCompleteController
  );
  let input = new Input52([search.name]);
  input.textValue = "hel";
  controller.input = input;
  controller.startSearch("hel");
  Assert.equal(controller.matchCount, 2);

  // 52 deletion: removeValueAt(index, true), no isRemovableAt.
  input.popupOpen = true;
  input.popup.selectedIndex = 0;
  Assert.ok(controller.handleDelete());
  Assert.deepEqual(result.removed, [["hello", true]]);
  Assert.equal(controller.matchCount, 1);

  // 52 entering: the value goes in with its reason, onTextEntered is the
  // 52 member.
  input.popup.selectedIndex = 0;
  controller.handleEnter(true);
  Assert.equal(input.textValue, "help");
  Assert.ok(
    input.reasons.includes(Ci.nsIAutoCompleteInput.TEXTVALUE_REASON_ENTERMATCH)
  );
  Assert.equal(input.entered, 1);
  Assert.deepEqual(input.accessed153, []);

  controller.input = null;
  unregisterAutoCompleteSearch(search);
});

add_task(function test_153_input() {
  let search = new AutoCompleteSearchBase(
    "test-153-search",
    new AutoCompleteResultBase(["moz", "mozilla"])
  );
  registerAutoCompleteSearch(search);

  let controller = Cc["@mozilla.org/autocomplete/controller;1"].createInstance(
    Ci.nsIAutoCompleteController153
  );
  let input = new Input52([search.name]);
  input.QueryInterface = ChromeUtils.generateQI([
    "nsIAutoCompleteInput",
    "nsIAutoCompleteInput153",
  ]);
  input.textValue = "mo";
  controller.input = input;
  controller.startSearch("mo");
  input.popup.selectedIndex = 1;
  controller.handleEnter153(true, null);
  Assert.equal(input.textValue, "mozilla");
  // A 153 input gets textValue and onTextEntered153.
  Assert.deepEqual(input.reasons, []);
  Assert.equal(input.entered, 0);
  Assert.ok(input.accessed153.includes("onTextEntered153"));

  controller.input = null;
  unregisterAutoCompleteSearch(search);
});

add_task(function test_search_descriptor_and_update() {
  let immediateResult = new AutoCompleteResultBase(["immediate"]);
  let immediate = new AutoCompleteSearchBase("test-52-immediate", null);
  immediate.started = 0;
  immediate.searchType =
    Ci.nsIAutoCompleteSearchDescriptor.SEARCH_TYPE_IMMEDIATE;
  immediate.clearingAutoFillSearchesAgain = false;
  immediate.QueryInterface = ChromeUtils.generateQI([
    "nsIFactory",
    "nsIAutoCompleteSearch",
    "nsIAutoCompleteSearchDescriptor",
  ]);
  immediate.startSearch = function (aString, aParam, aPrevious, aListener) {
    this.started++;
    immediateResult.searchResult = Ci.nsIAutoCompleteResult.RESULT_SUCCESS;
    aListener.onSearchResult(this, immediateResult);
    // 52 observers take updated results.
    let updated = new AutoCompleteResultBase(["one", "two", "three"]);
    updated.searchResult = Ci.nsIAutoCompleteResult.RESULT_SUCCESS;
    aListener.onUpdateSearchResult(this, updated);
  };
  registerAutoCompleteSearch(immediate);

  let delayed = new AutoCompleteSearchBase(
    "test-52-delayed",
    new AutoCompleteResultBase(["delayed"])
  );
  delayed.started = 0;
  delayed.startSearch = function () {
    this.started++;
  };
  registerAutoCompleteSearch(delayed);

  let controller = Cc["@mozilla.org/autocomplete/controller;1"].createInstance(
    Ci.nsIAutoCompleteController
  );
  let input = new Input52([immediate.name, delayed.name]);
  input.timeout = 100000;
  controller.input = input;
  controller.startSearch("x");
  Assert.equal(immediate.started, 1, "the immediate search started at once");
  Assert.equal(delayed.started, 0, "the delayed search waits for the timer");
  Assert.equal(controller.matchCount, 3);
  Assert.equal(controller.getValueAt(0), "one");

  controller.stopSearch();
  controller.input = null;
  unregisterAutoCompleteSearch(immediate);
  unregisterAutoCompleteSearch(delayed);
});
