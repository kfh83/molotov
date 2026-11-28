/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "inDOMUtils.h"

#include "jsapi.h"
#include "js/PropertyAndElement.h"
#include "mozilla/Maybe.h"
#include "mozilla/PresShell.h"
#include "mozilla/ServoBindings.h"
#include "mozilla/ServoCSSParser.h"
#include "mozilla/StyleSheet.h"
#include "mozilla/TextUtils.h"
#include "mozilla/css/Rule.h"
#include "mozilla/dom/BindingUtils.h"
#include "mozilla/dom/CSSStyleRule.h"
#include "mozilla/dom/CharacterData.h"
#include "mozilla/dom/ContentList.h"
#include "mozilla/dom/DOM52.h"
#include "mozilla/dom/Document.h"
#include "mozilla/dom/Element.h"
#include "mozilla/dom/InspectorCSSParser.h"
#include "mozilla/dom/InspectorFontFace.h"
#include "mozilla/dom/InspectorUtils.h"
#include "mozilla/dom/InspectorUtilsBinding.h"
#include "mozilla/dom/ScriptSettings.h"
#include "mozilla/dom/ToJSValue.h"
#include "nsArray.h"
#include "nsColor.h"
#include "nsContentUtils.h"
#include "nsFontFace.h"
#include "nsFontFaceList.h"
#include "nsIDOMCSSRule.h"
#include "nsIDOMCSSStyleRule.h"
#include "nsIDOMCSSStyleSheet.h"
#include "nsIDOMCharacterData.h"
#include "nsIDOMDocument.h"
#include "nsIDOMElement.h"
#include "nsIDOMNode.h"
#include "nsIDOMNodeList.h"
#include "nsIDOMRange.h"
#include "nsIMutableArray.h"
#include "nsQueryObject.h"
#include "nsRange.h"
#include "nsString.h"
#include "xpcpublic.h"

using namespace mozilla;
using namespace mozilla::dom;

namespace {

// InspectorUtils' static methods take the WebIDL caller's global; XPCOM
// callers get the privileged junk scope.
class MOZ_STACK_CLASS InspectorGlobal final {
 public:
  InspectorGlobal() {
    JSObject* scope = xpc::PrivilegedJunkScope();
    if (scope && mJSAPI.Init(scope)) {
      mGlobal.emplace(mJSAPI.cx(), scope);
    }
  }

  bool Ok() const { return mGlobal.isSome(); }
  operator GlobalObject&() { return *mGlobal; }

 private:
  AutoJSAPI mJSAPI;
  Maybe<GlobalObject> mGlobal;
};

}  // namespace

#define ENSURE_INSPECTOR_GLOBAL(_name) \
  InspectorGlobal _name;               \
  NS_ENSURE_TRUE(_name.Ok(), NS_ERROR_UNEXPECTED)

template <class T>
static already_AddRefed<T> NodeFrom(nsISupports* aNode) {
  nsCOMPtr<nsINode> node = do_QueryInterface(aNode);
  RefPtr<T> result = T::FromNodeOrNull(node.get());
  return result.forget();
}

static already_AddRefed<CSSStyleRule> StyleRuleFrom(
    nsIDOMCSSStyleRule* aRule) {
  if (!aRule) {
    return nullptr;
  }
  css::Rule* rule = aRule->GetCSSRule();
  if (!rule || rule->Type() != StyleCssRuleType::Style) {
    return nullptr;
  }
  RefPtr<CSSStyleRule> styleRule = static_cast<CSSStyleRule*>(rule);
  return styleRule.forget();
}

static void ToWStringArray(const nsTArray<nsString>& aArray,
                           uint32_t* aLength, char16_t*** aValues) {
  char16_t** ret =
      static_cast<char16_t**>(moz_xmalloc(aArray.Length() * sizeof(char16_t*)));
  for (uint32_t i = 0; i < aArray.Length(); ++i) {
    ret[i] = ToNewUnicode(aArray[i]);
  }
  *aLength = aArray.Length();
  *aValues = ret;
}

inDOMUtils::inDOMUtils() = default;

inDOMUtils::~inDOMUtils() = default;

NS_IMPL_ISUPPORTS(inDOMUtils, inIDOMUtils)

Document* inDOMUtils::StyleDocument() {
  if (!mStyleDocument) {
    mStyleDocument = nsContentUtils::CreateInertHTMLDocument(nullptr);
  }
  return mStyleDocument;
}

NS_IMETHODIMP
inDOMUtils::GetAllStyleSheets(nsIDOMDocument* aDocument, uint32_t* aLength,
                              nsISupports*** aSheets) {
  NS_ENSURE_ARG_POINTER(aDocument);
  RefPtr<Document> document = NodeFrom<Document>(aDocument);
  NS_ENSURE_ARG_POINTER(document);
  ENSURE_INSPECTOR_GLOBAL(global);

  nsTArray<RefPtr<StyleSheet>> sheets;
  InspectorUtils::GetAllStyleSheets(global, *document, false, sheets);

  nsISupports** ret = static_cast<nsISupports**>(
      moz_xmalloc(sheets.Length() * sizeof(nsISupports*)));
  for (size_t i = 0; i < sheets.Length(); i++) {
    NS_ADDREF(ret[i] =
                  NS_ISUPPORTS_CAST(nsICSSLoaderObserver*, sheets[i].get()));
  }

  *aLength = sheets.Length();
  *aSheets = ret;
  return NS_OK;
}

NS_IMETHODIMP
inDOMUtils::GetCSSStyleRules(nsIDOMElement* aElement,
                             const nsAString& aPseudo,
                             nsIArrayExtensions** _retval) {
  NS_ENSURE_ARG_POINTER(aElement);
  *_retval = nullptr;

  RefPtr<Element> element = NodeFrom<Element>(aElement);
  NS_ENSURE_STATE(element);

  Document* doc = element->GetComposedDoc();
  if (!doc || !doc->GetPresShell()) {
    // Not in a document with a presshell: no rules, as in 52.
    return NS_OK;
  }

  ENSURE_INSPECTOR_GLOBAL(global);
  nsTArray<OwningCSSRuleOrInspectorDeclaration> matched;
  InspectorUtils::GetMatchingCSSRules(global, *element, aPseudo, false, false,
                                      matched);

  nsCOMPtr<nsIMutableArray> rules = nsArray::Create();
  for (const OwningCSSRuleOrInspectorDeclaration& entry : matched) {
    if (!entry.IsCSSRule()) {
      continue;
    }
    css::Rule* rule = entry.GetAsCSSRule();
    if (rule->Type() == StyleCssRuleType::Style) {
      rules->AppendElement(static_cast<nsISupports*>(rule), false);
    }
  }

  rules.forget(_retval);
  return NS_OK;
}

NS_IMETHODIMP
inDOMUtils::GetRuleLine(nsIDOMCSSRule* aRule, uint32_t* _retval) {
  NS_ENSURE_ARG_POINTER(aRule);
  RefPtr<css::Rule> rule = aRule->GetCSSRule();
  NS_ENSURE_TRUE(rule, NS_ERROR_FAILURE);
  ENSURE_INSPECTOR_GLOBAL(global);
  *_retval = InspectorUtils::GetRuleLine(global, *rule);
  return NS_OK;
}

NS_IMETHODIMP
inDOMUtils::GetRuleColumn(nsIDOMCSSRule* aRule, uint32_t* _retval) {
  NS_ENSURE_ARG_POINTER(aRule);
  RefPtr<css::Rule> rule = aRule->GetCSSRule();
  NS_ENSURE_TRUE(rule, NS_ERROR_FAILURE);
  ENSURE_INSPECTOR_GLOBAL(global);
  *_retval = InspectorUtils::GetRuleColumn(global, *rule);
  return NS_OK;
}

NS_IMETHODIMP
inDOMUtils::GetRelativeRuleLine(nsIDOMCSSRule* aRule, uint32_t* _retval) {
  NS_ENSURE_ARG_POINTER(aRule);
  RefPtr<css::Rule> rule = aRule->GetCSSRule();
  NS_ENSURE_TRUE(rule, NS_ERROR_FAILURE);
  ENSURE_INSPECTOR_GLOBAL(global);
  *_retval = InspectorUtils::GetRelativeRuleLine(global, *rule);
  return NS_OK;
}

NS_IMETHODIMP
inDOMUtils::GetCSSLexer(const nsAString& aText, JSContext* aCx,
                        JS::MutableHandle<JS::Value> aResult) {
  MOZ_ASSERT(JS::CurrentGlobalOrNull(aCx));
  JS::Rooted<JSObject*> scope(aCx, JS::CurrentGlobalOrNull(aCx));
  UniquePtr<InspectorCSSParser> lexer =
      MakeUnique<InspectorCSSParser>(NS_ConvertUTF16toUTF8(aText));
  if (!WrapNewBindingNonWrapperCachedObject(aCx, scope, lexer, aResult)) {
    return NS_ERROR_FAILURE;
  }
  return NS_OK;
}

NS_IMETHODIMP
inDOMUtils::GetSelectorCount(nsIDOMCSSStyleRule* aRule, uint32_t* aCount) {
  RefPtr<CSSStyleRule> rule = StyleRuleFrom(aRule);
  NS_ENSURE_TRUE(rule, NS_ERROR_INVALID_POINTER);
  *aCount = rule->SelectorCount();
  return NS_OK;
}

NS_IMETHODIMP
inDOMUtils::GetSelectorText(nsIDOMCSSStyleRule* aRule,
                            uint32_t aSelectorIndex, nsAString& aText) {
  RefPtr<CSSStyleRule> rule = StyleRuleFrom(aRule);
  NS_ENSURE_TRUE(rule, NS_ERROR_INVALID_POINTER);
  NS_ENSURE_TRUE(aSelectorIndex < rule->SelectorCount(), NS_ERROR_INVALID_ARG);

  nsAutoCString text;
  rule->SelectorTextAt(aSelectorIndex, false, text);
  CopyUTF8toUTF16(text, aText);
  return NS_OK;
}

NS_IMETHODIMP
inDOMUtils::GetSpecificity(nsIDOMCSSStyleRule* aRule,
                           uint32_t aSelectorIndex, uint64_t* aSpecificity) {
  RefPtr<CSSStyleRule> rule = StyleRuleFrom(aRule);
  NS_ENSURE_TRUE(rule, NS_ERROR_INVALID_POINTER);
  NS_ENSURE_TRUE(aSelectorIndex < rule->SelectorCount(), NS_ERROR_INVALID_ARG);

  // Servo packs ids, classes and elements in 10-bit fields; 52 used 8-bit
  // fields (ids 0x10000, classes 0x100, elements 0x1).
  uint64_t specificity = rule->SelectorSpecificityAt(aSelectorIndex, false);
  *aSpecificity = (((specificity >> 20) & 0x3ff) << 16) |
                  (((specificity >> 10) & 0x3ff) << 8) | (specificity & 0x3ff);
  return NS_OK;
}

NS_IMETHODIMP
inDOMUtils::SelectorMatchesElement(nsIDOMElement* aElement,
                                   nsIDOMCSSStyleRule* aRule,
                                   uint32_t aSelectorIndex,
                                   const nsAString& aPseudo, bool* aMatches) {
  RefPtr<Element> element = NodeFrom<Element>(aElement);
  NS_ENSURE_ARG_POINTER(element);

  RefPtr<CSSStyleRule> rule = StyleRuleFrom(aRule);
  NS_ENSURE_TRUE(rule, NS_ERROR_INVALID_POINTER);
  NS_ENSURE_TRUE(aSelectorIndex < rule->SelectorCount(), NS_ERROR_INVALID_ARG);

  *aMatches =
      rule->SelectorMatchesElement(aSelectorIndex, *element, aPseudo, false);
  return NS_OK;
}

NS_IMETHODIMP
inDOMUtils::IsInheritedProperty(const nsAString& aPropertyName,
                                bool* _retval) {
  Document* doc = StyleDocument();
  NS_ENSURE_TRUE(doc, NS_ERROR_UNEXPECTED);
  ENSURE_INSPECTOR_GLOBAL(global);
  *_retval = InspectorUtils::IsInheritedProperty(
      global, *doc, NS_ConvertUTF16toUTF8(aPropertyName));
  return NS_OK;
}

NS_IMETHODIMP
inDOMUtils::GetCSSPropertyNames(uint32_t aFlags, uint32_t* aCount,
                                char16_t*** aProps) {
  ENSURE_INSPECTOR_GLOBAL(global);
  PropertyNamesOptions options;
  options.mIncludeAliases = !!(aFlags & INCLUDE_ALIASES);
  options.mIncludeShorthands = !(aFlags & EXCLUDE_SHORTHANDS);
  options.mIncludeExperimentals = false;

  nsTArray<nsString> props;
  InspectorUtils::GetCSSPropertyNames(global, options, props);
  ToWStringArray(props, aCount, aProps);
  return NS_OK;
}

NS_IMETHODIMP
inDOMUtils::GetCSSValuesForProperty(const nsAString& aProperty,
                                    uint32_t* aLength, char16_t*** aValues) {
  ENSURE_INSPECTOR_GLOBAL(global);
  nsTArray<nsString> values;
  ErrorResult rv;
  InspectorUtils::GetCSSValuesForProperty(
      global, NS_ConvertUTF16toUTF8(aProperty), values, rv);
  if (rv.Failed()) {
    return rv.StealNSResult();
  }
  ToWStringArray(values, aLength, aValues);
  return NS_OK;
}

// 52's NS_ColorNameToRGB: CSS named colors only (no system colors,
// currentColor or transparent).
static bool NamedColorToRGB(const nsAString& aColorName, nscolor* aColor) {
  if (aColorName.IsEmpty()) {
    return false;
  }
  for (uint32_t i = 0; i < aColorName.Length(); ++i) {
    char16_t c = aColorName[i];
    if (!IsAsciiAlpha(c)) {
      return false;
    }
  }

  NS_ConvertUTF16toUTF8 name(aColorName);
  ToLowerCase(name);
  nscolor color;
  if (!ServoCSSParser::ComputeColor(nullptr, NS_RGB(0, 0, 0), name, &color) ||
      NS_GET_A(color) != 255) {
    return false;
  }

  // The name must be one of the names Servo knows for that value.
  nsAutoCString canonical;
  if (!Servo_SlowRgbToColorName(NS_GET_R(color), NS_GET_G(color),
                                NS_GET_B(color), &canonical)) {
    return false;
  }
  if (!name.Equals(canonical)) {
    nsAutoCString grey(canonical);
    grey.ReplaceSubstring("gray", "grey");
    if (!name.Equals(grey) &&
        !(canonical.EqualsLiteral("aqua") && name.EqualsLiteral("cyan")) &&
        !(canonical.EqualsLiteral("fuchsia") &&
          name.EqualsLiteral("magenta"))) {
      return false;
    }
  }

  *aColor = color;
  return true;
}

NS_IMETHODIMP
inDOMUtils::ColorNameToRGB(const nsAString& aColorName, JSContext* aCx,
                           JS::MutableHandle<JS::Value> aValue) {
  nscolor color;
  if (!NamedColorToRGB(aColorName, &color)) {
    return NS_ERROR_INVALID_ARG;
  }

  JS::Rooted<JSObject*> triple(aCx, JS_NewPlainObject(aCx));
  if (!triple ||
      !JS_DefineProperty(aCx, triple, "r", int32_t(NS_GET_R(color)),
                         JSPROP_ENUMERATE) ||
      !JS_DefineProperty(aCx, triple, "g", int32_t(NS_GET_G(color)),
                         JSPROP_ENUMERATE) ||
      !JS_DefineProperty(aCx, triple, "b", int32_t(NS_GET_B(color)),
                         JSPROP_ENUMERATE)) {
    return NS_ERROR_FAILURE;
  }

  aValue.setObject(*triple);
  return NS_OK;
}

NS_IMETHODIMP
inDOMUtils::RgbToColorName(uint8_t aR, uint8_t aG, uint8_t aB,
                           nsAString& aColorName) {
  ENSURE_INSPECTOR_GLOBAL(global);
  nsAutoCString name;
  InspectorUtils::RgbToColorName(global, aR, aG, aB, name);
  if (name.IsEmpty()) {
    aColorName.Truncate();
    return NS_ERROR_INVALID_ARG;
  }
  CopyASCIItoUTF16(name, aColorName);
  return NS_OK;
}

NS_IMETHODIMP
inDOMUtils::ColorToRGBA(const nsAString& aColorString, JSContext* aCx,
                        JS::MutableHandle<JS::Value> aValue) {
  JS::Rooted<JSObject*> scope(aCx, JS::CurrentGlobalOrNull(aCx));
  NS_ENSURE_TRUE(scope, NS_ERROR_UNEXPECTED);
  GlobalObject global(aCx, scope);

  Nullable<InspectorRGBATuple> tuple;
  InspectorUtils::ColorToRGBA(global, NS_ConvertUTF16toUTF8(aColorString),
                              tuple);
  if (tuple.IsNull()) {
    aValue.setNull();
    return NS_OK;
  }

  if (!ToJSValue(aCx, tuple.Value(), aValue)) {
    return NS_ERROR_FAILURE;
  }
  return NS_OK;
}

NS_IMETHODIMP
inDOMUtils::IsValidCSSColor(const nsAString& aColorString, bool* _retval) {
  ENSURE_INSPECTOR_GLOBAL(global);
  *_retval = InspectorUtils::IsValidCSSColor(
      global, NS_ConvertUTF16toUTF8(aColorString));
  return NS_OK;
}

NS_IMETHODIMP
inDOMUtils::CssPropertyIsValid(const nsAString& aPropertyName,
                               const nsAString& aPropertyValue,
                               bool* _retval) {
  static const char kWhitespace[] = " \t\n\r\f";

  NS_ConvertUTF16toUTF8 property(aPropertyName);
  nsAutoCString value;
  CopyUTF16toUTF8(aPropertyValue, value);
  value.Trim(kWhitespace);

  // 52 accepted a trailing "!important".
  if (StringEndsWith(value, "important"_ns,
                     nsCaseInsensitiveCStringComparator)) {
    nsAutoCString head(Substring(value, 0, value.Length() - 9));
    head.Trim(kWhitespace, false, true);
    if (StringEndsWith(head, "!"_ns)) {
      head.Truncate(head.Length() - 1);
      head.Trim(kWhitespace, false, true);
      value = head;
    }
  }

  *_retval = Servo_CSSSupports2(&property, &value);
  return NS_OK;
}

NS_IMETHODIMP
inDOMUtils::GetSubpropertiesForCSSProperty(const nsAString& aProperty,
                                           uint32_t* aLength,
                                           char16_t*** aValues) {
  ENSURE_INSPECTOR_GLOBAL(global);
  nsTArray<nsString> values;
  ErrorResult rv;
  InspectorUtils::GetSubpropertiesForCSSProperty(
      global, NS_ConvertUTF16toUTF8(aProperty), values, rv);
  if (rv.Failed()) {
    return rv.StealNSResult();
  }
  ToWStringArray(values, aLength, aValues);
  return NS_OK;
}

NS_IMETHODIMP
inDOMUtils::CssPropertyIsShorthand(const nsAString& aProperty,
                                   bool* _retval) {
  ENSURE_INSPECTOR_GLOBAL(global);
  ErrorResult rv;
  *_retval = InspectorUtils::CssPropertyIsShorthand(
      global, NS_ConvertUTF16toUTF8(aProperty), rv);
  return rv.StealNSResult();
}

NS_IMETHODIMP
inDOMUtils::CssPropertySupportsType(const nsAString& aProperty,
                                    uint32_t aType, bool* _retval) {
  ENSURE_INSPECTOR_GLOBAL(global);
  NS_ConvertUTF16toUTF8 property(aProperty);

  ErrorResult rv;
  bool isShorthand = InspectorUtils::CssPropertyIsShorthand(global, property, rv);
  if (rv.Failed()) {
    return rv.StealNSResult();
  }

  // Custom properties take any value.
  if (StringBeginsWith(property, "--"_ns)) {
    *_retval = false;
    return NS_OK;
  }

  Maybe<InspectorPropertyType> servoType;
  nsAutoCString sample;
  switch (aType) {
    case TYPE_LENGTH:
      sample.AssignLiteral("1px");
      break;
    case TYPE_PERCENTAGE:
      sample.AssignLiteral("1%");
      break;
    case TYPE_COLOR:
      servoType.emplace(InspectorPropertyType::Color);
      break;
    case TYPE_URL:
      sample.AssignLiteral("url(x)");
      break;
    case TYPE_ANGLE:
      sample.AssignLiteral("1deg");
      break;
    case TYPE_FREQUENCY:
      sample.AssignLiteral("1hz");
      break;
    case TYPE_TIME:
      sample.AssignLiteral("1s");
      break;
    case TYPE_GRADIENT:
      servoType.emplace(InspectorPropertyType::Gradient);
      break;
    case TYPE_TIMING_FUNCTION:
      servoType.emplace(InspectorPropertyType::Timing_function);
      break;
    case TYPE_IMAGE_RECT:
      sample.AssignLiteral("-moz-image-rect(url(x), 0, 0, 0, 0)");
      break;
    case TYPE_NUMBER:
      sample.AssignLiteral("1");
      break;
    default:
      return NS_ERROR_NOT_AVAILABLE;
  }

  if (servoType) {
    *_retval =
        InspectorUtils::CssPropertySupportsType(global, property, *servoType, rv);
    return rv.StealNSResult();
  }

  // Types Servo doesn't classify: does the property (or, for shorthands, one
  // of its longhands) accept a value of that type?
  if (!isShorthand) {
    *_retval = Servo_CSSSupports2(&property, &sample);
    return NS_OK;
  }

  // border resets border-image but can't parse an image.
  if (property.EqualsLiteral("border")) {
    *_retval = aType == TYPE_LENGTH;
    return NS_OK;
  }

  nsTArray<nsString> longhands;
  InspectorUtils::GetSubpropertiesForCSSProperty(global, property, longhands,
                                                 rv);
  if (rv.Failed()) {
    return rv.StealNSResult();
  }
  *_retval = false;
  for (const nsString& longhand : longhands) {
    NS_ConvertUTF16toUTF8 name(longhand);
    if (Servo_CSSSupports2(&name, &sample)) {
      *_retval = true;
      break;
    }
  }
  return NS_OK;
}

NS_IMETHODIMP
inDOMUtils::IsIgnorableWhitespace(nsIDOMCharacterData* aDataNode,
                                  bool* aReturn) {
  NS_ENSURE_ARG_POINTER(aDataNode);
  RefPtr<CharacterData> data = NodeFrom<CharacterData>(aDataNode);
  NS_ENSURE_ARG_POINTER(data);
  *aReturn = InspectorUtils::IsIgnorableWhitespace(*data);
  return NS_OK;
}

NS_IMETHODIMP
inDOMUtils::GetParentForNode(nsIDOMNode* aNode,
                             bool aShowingAnonymousContent,
                             nsIDOMNode** aParent) {
  NS_ENSURE_ARG_POINTER(aNode);
  nsCOMPtr<nsINode> node = do_QueryInterface(aNode);
  NS_ENSURE_ARG_POINTER(node);

  nsCOMPtr<nsIDOMNode> parent = do_QueryInterface(
      InspectorUtils::GetParentForNode(*node, aShowingAnonymousContent));
  parent.forget(aParent);
  return NS_OK;
}

NS_IMETHODIMP
inDOMUtils::GetChildrenForNode(nsIDOMNode* aNode,
                               bool aShowingAnonymousContent,
                               nsIDOMNodeList** aChildren) {
  NS_ENSURE_ARG_POINTER(aNode);
  nsCOMPtr<nsINode> node = do_QueryInterface(aNode);
  NS_ENSURE_ARG_POINTER(node);

  RefPtr<NodeList> kids;
  if (aShowingAnonymousContent && node->IsContent()) {
    AutoTArray<RefPtr<nsINode>, 8> children;
    InspectorUtils::GetChildrenForNode(*node, true, false, false, children);
    RefPtr<SimpleContentList> list = new SimpleContentList(node);
    for (nsINode* child : children) {
      if (child->IsContent()) {
        list->AppendElement(child->AsContent());
      }
    }
    kids = list;
  } else {
    kids = node->ChildNodes();
  }

  nsCOMPtr<nsIDOMNodeList> domKids = do_QueryInterface(kids.get());
  domKids.forget(aChildren);
  return NS_OK;
}

NS_IMETHODIMP
inDOMUtils::GetBindingURLs(nsIDOMElement* aElement, nsIArray** _retval) {
  NS_ENSURE_ARG_POINTER(aElement);
  RefPtr<Element> element = NodeFrom<Element>(aElement);
  NS_ENSURE_ARG_POINTER(element);

  // XBL is gone: no element has bindings.
  nsCOMPtr<nsIMutableArray> urls = nsArray::Create();
  urls.forget(_retval);
  return NS_OK;
}

NS_IMETHODIMP
inDOMUtils::GetContentState(nsIDOMElement* aElement, uint64_t* aState) {
  *aState = 0;
  RefPtr<Element> element = NodeFrom<Element>(aElement);
  NS_ENSURE_ARG_POINTER(element);
  ENSURE_INSPECTOR_GLOBAL(global);
  *aState = InspectorUtils::GetContentState(global, *element);
  return NS_OK;
}

NS_IMETHODIMP
inDOMUtils::SetContentState(nsIDOMElement* aElement, uint64_t aState,
                            bool* aRetVal) {
  NS_ENSURE_ARG_POINTER(aElement);
  RefPtr<Element> element = NodeFrom<Element>(aElement);
  NS_ENSURE_TRUE(element, NS_ERROR_INVALID_ARG);
  ENSURE_INSPECTOR_GLOBAL(global);
  ErrorResult rv;
  *aRetVal = InspectorUtils::SetContentState(global, *element, aState, rv);
  return rv.StealNSResult();
}

NS_IMETHODIMP
inDOMUtils::RemoveContentState(nsIDOMElement* aElement, uint64_t aState,
                               bool* aRetVal) {
  NS_ENSURE_ARG_POINTER(aElement);
  RefPtr<Element> element = NodeFrom<Element>(aElement);
  NS_ENSURE_TRUE(element, NS_ERROR_INVALID_ARG);
  ENSURE_INSPECTOR_GLOBAL(global);
  ErrorResult rv;
  *aRetVal =
      InspectorUtils::RemoveContentState(global, *element, aState, false, rv);
  return rv.StealNSResult();
}

NS_IMETHODIMP
inDOMUtils::GetUsedFontFaces(nsIDOMRange* aRange,
                             nsIDOMFontFaceList** aFontFaceList) {
  NS_ENSURE_ARG_POINTER(aRange);
  RefPtr<nsRange> range = RangeFrom52(aRange);
  NS_ENSURE_ARG_POINTER(range);
  ENSURE_INSPECTOR_GLOBAL(global);

  nsTArray<UniquePtr<InspectorFontFace>> faces;
  ErrorResult rv;
  InspectorUtils::GetUsedFontFaces(global, *range, 0, true, faces, rv);
  if (rv.Failed()) {
    return rv.StealNSResult();
  }

  RefPtr<nsFontFaceList> list = new nsFontFaceList();
  for (UniquePtr<InspectorFontFace>& face : faces) {
    nsCOMPtr<nsIDOMFontFace> domFace = new nsFontFace(std::move(face));
    list->AppendFace(domFace);
  }
  list.forget(aFontFaceList);
  return NS_OK;
}

NS_IMETHODIMP
inDOMUtils::GetCSSPseudoElementNames(uint32_t* aLength, char16_t*** aNames) {
  ENSURE_INSPECTOR_GLOBAL(global);
  nsTArray<nsString> names;
  InspectorUtils::GetCSSPseudoElementNames(global, names);
  // 52 listed the single-colon atoms (":before").
  for (nsString& name : names) {
    if (StringBeginsWith(name, u"::"_ns)) {
      name.Cut(0, 1);
    }
  }
  ToWStringArray(names, aLength, aNames);
  return NS_OK;
}

NS_IMETHODIMP
inDOMUtils::AddPseudoClassLock(nsIDOMElement* aElement,
                               const nsAString& aPseudoClass) {
  RefPtr<Element> element = NodeFrom<Element>(aElement);
  NS_ENSURE_ARG_POINTER(element);
  ENSURE_INSPECTOR_GLOBAL(global);
  InspectorUtils::AddPseudoClassLock(global, *element, aPseudoClass, true);
  return NS_OK;
}

NS_IMETHODIMP
inDOMUtils::RemovePseudoClassLock(nsIDOMElement* aElement,
                                  const nsAString& aPseudoClass) {
  RefPtr<Element> element = NodeFrom<Element>(aElement);
  NS_ENSURE_ARG_POINTER(element);
  ENSURE_INSPECTOR_GLOBAL(global);
  InspectorUtils::RemovePseudoClassLock(global, *element, aPseudoClass);
  return NS_OK;
}

NS_IMETHODIMP
inDOMUtils::HasPseudoClassLock(nsIDOMElement* aElement,
                               const nsAString& aPseudoClass, bool* _retval) {
  RefPtr<Element> element = NodeFrom<Element>(aElement);
  NS_ENSURE_ARG_POINTER(element);
  ENSURE_INSPECTOR_GLOBAL(global);
  *_retval = InspectorUtils::HasPseudoClassLock(global, *element, aPseudoClass);
  return NS_OK;
}

NS_IMETHODIMP
inDOMUtils::ClearPseudoClassLocks(nsIDOMElement* aElement) {
  RefPtr<Element> element = NodeFrom<Element>(aElement);
  NS_ENSURE_ARG_POINTER(element);
  ENSURE_INSPECTOR_GLOBAL(global);
  InspectorUtils::ClearPseudoClassLocks(global, *element);
  return NS_OK;
}

NS_IMETHODIMP
inDOMUtils::ParseStyleSheet(nsIDOMCSSStyleSheet* aSheet,
                            const nsAString& aInput) {
  RefPtr<StyleSheet> sheet = do_QueryObject(aSheet);
  NS_ENSURE_ARG_POINTER(sheet);
  ENSURE_INSPECTOR_GLOBAL(global);
  ErrorResult rv;
  InspectorUtils::ParseStyleSheet(global, *sheet, NS_ConvertUTF16toUTF8(aInput),
                                  rv);
  return rv.StealNSResult();
}

MOZ_CAN_RUN_SCRIPT_BOUNDARY NS_IMETHODIMP
inDOMUtils::ScrollElementIntoView(nsIDOMElement* aElement) {
  nsCOMPtr<nsIContent> content = do_QueryInterface(aElement);
  NS_ENSURE_ARG_POINTER(content);

  RefPtr<PresShell> presShell = content->OwnerDoc()->GetPresShell();
  if (!presShell) {
    return NS_OK;
  }

  presShell->ScrollContentIntoView(content, AxisScrollParams(),
                                   AxisScrollParams(),
                                   ScrollFlags::ScrollOverflowHidden);
  return NS_OK;
}
