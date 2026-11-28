/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "mozilla/CSSOM52.h"

#include "mozilla/ErrorResult.h"
#include "mozilla/ServoCSSRuleList.h"
#include "mozilla/ServoStyleConsts.h"
#include "mozilla/StyleSheet.h"
#include "mozilla/StyleSheetInlines.h"
#include "mozilla/css/GroupRule.h"
#include "mozilla/css/Rule.h"
#include "mozilla/dom/CSSCounterStyleRule.h"
#include "mozilla/dom/CSSFontFaceRule.h"
#include "mozilla/dom/CSSFontFeatureValuesRule.h"
#include "mozilla/dom/CSSImportRule.h"
#include "mozilla/dom/CSSKeyframeRule.h"
#include "mozilla/dom/CSSKeyframesRule.h"
#include "mozilla/dom/CSSMediaRule.h"
#include "mozilla/dom/CSSPageRule.h"
#include "mozilla/dom/CSSRuleList.h"
#include "mozilla/dom/CSSStyleRule.h"
#include "mozilla/dom/MediaList.h"
#include "nsContentUtils.h"
#include "nsCycleCollectionParticipant.h"
#include "nsDOMCSSDeclaration.h"
#include "nsICSSDeclaration.h"
#include "nsIDOMCSSCounterStyleRule.h"
#include "nsIDOMCSSFontFaceRule.h"
#include "nsIDOMCSSFontFeatureValuesRule.h"
#include "nsIDOMCSSImportRule.h"
#include "nsIDOMCSSKeyframeRule.h"
#include "nsIDOMCSSKeyframesRule.h"
#include "nsIDOMCSSMediaRule.h"
#include "nsIDOMCSSMozDocumentRule.h"
#include "nsIDOMCSSPageRule.h"
#include "nsIDOMCSSRuleList.h"
#include "nsIDOMCSSStyleDeclaration.h"
#include "nsIDOMCSSStyleRule.h"
#include "nsIDOMCSSStyleSheet.h"
#include "nsIDOMCSSSupportsRule.h"
#include "nsIDOMCSSValue.h"
#include "nsIDOMMediaList.h"
#include "nsIDOMNode.h"
#include "nsINode.h"

namespace mozilla::cssom52 {

using dom::CSSCounterStyleRule;
using dom::CSSFontFaceRule;
using dom::CSSFontFeatureValuesRule;
using dom::CSSImportRule;
using dom::CSSKeyframeRule;
using dom::CSSKeyframesRule;
using dom::CSSMediaRule;
using dom::CSSPageRule;
using dom::CSSStyleRule;
using RuleType = StyleCssRuleType;

template <class T>
static nsresult Return52(nsISupports* aObject, T** aResult) {
  nsCOMPtr<T> result = do_QueryInterface(aObject);
  result.forget(aResult);
  return NS_OK;
}

static already_AddRefed<nsISupports> AddRefed52(nsISupports* aInterface) {
  NS_ADDREF(aInterface);
  return already_AddRefed<nsISupports>(aInterface);
}

// nsIDOMStyleSheet, nsIDOMCSSStyleSheet

class StyleSheet52 final : public nsIDOMCSSStyleSheet {
 public:
  explicit StyleSheet52(StyleSheet* aSheet) : mSheet(aSheet) {}

  NS_DECL_CYCLE_COLLECTING_ISUPPORTS
  NS_DECL_CYCLE_COLLECTION_CLASS(StyleSheet52)
  NS_DECL_NSIDOMSTYLESHEET
  NS_DECL_NSIDOMCSSSTYLESHEET

 private:
  ~StyleSheet52() = default;

  RefPtr<StyleSheet> mSheet;
};

NS_IMPL_CYCLE_COLLECTION(StyleSheet52, mSheet)
NS_IMPL_CYCLE_COLLECTING_ADDREF(StyleSheet52)
NS_IMPL_CYCLE_COLLECTING_RELEASE(StyleSheet52)

NS_INTERFACE_MAP_BEGIN_CYCLE_COLLECTION(StyleSheet52)
  NS_INTERFACE_MAP_ENTRY(nsIDOMStyleSheet)
  NS_INTERFACE_MAP_ENTRY(nsIDOMCSSStyleSheet)
NS_INTERFACE_MAP_END_AGGREGATED(mSheet)

NS_IMETHODIMP
StyleSheet52::GetType(nsAString& aType) {
  mSheet->GetType(aType);
  return NS_OK;
}

NS_IMETHODIMP
StyleSheet52::GetDisabled(bool* aDisabled) {
  *aDisabled = mSheet->Disabled();
  return NS_OK;
}

NS_IMETHODIMP
StyleSheet52::SetDisabled(bool aDisabled) {
  mSheet->SetDisabled(aDisabled);
  return NS_OK;
}

NS_IMETHODIMP
StyleSheet52::GetOwnerNode(nsIDOMNode** aOwnerNode) {
  return Return52(ToSupports(mSheet->GetOwnerNode()), aOwnerNode);
}

NS_IMETHODIMP
StyleSheet52::GetParentStyleSheet(nsIDOMStyleSheet** aParentStyleSheet) {
  return Return52(mSheet->GetParentSheet(), aParentStyleSheet);
}

NS_IMETHODIMP
StyleSheet52::GetHref(nsAString& aHref) {
  ErrorResult rv;
  mSheet->GetHref(aHref, rv);
  return rv.StealNSResult();
}

NS_IMETHODIMP
StyleSheet52::GetTitle(nsAString& aTitle) {
  mSheet->GetTitle(aTitle);
  return NS_OK;
}

NS_IMETHODIMP
StyleSheet52::GetMedia(nsIDOMMediaList** aMedia) {
  return Return52(mSheet->Media(), aMedia);
}

NS_IMETHODIMP
StyleSheet52::GetOwnerRule(nsIDOMCSSRule** aOwnerRule) {
  RefPtr<css::Rule> rule = mSheet->GetDOMOwnerRule();
  return Return52(rule, aOwnerRule);
}

NS_IMETHODIMP
StyleSheet52::GetCssRules(nsIDOMCSSRuleList** aCssRules) {
  ErrorResult rv;
  dom::CSSRuleList* rules =
      mSheet->GetCssRules(*nsContentUtils::SubjectPrincipal(), rv);
  if (rv.Failed()) {
    return rv.StealNSResult();
  }
  return Return52(rules, aCssRules);
}

NS_IMETHODIMP
StyleSheet52::InsertRule(const nsAString& aRule, uint32_t aIndex,
                         uint32_t* aResult) {
  ErrorResult rv;
  *aResult = mSheet->InsertRule(NS_ConvertUTF16toUTF8(aRule), aIndex,
                                *nsContentUtils::SubjectPrincipal(), rv);
  return rv.StealNSResult();
}

NS_IMETHODIMP
StyleSheet52::DeleteRule(uint32_t aIndex) {
  ErrorResult rv;
  mSheet->DeleteRule(aIndex, *nsContentUtils::SubjectPrincipal(), rv);
  return rv.StealNSResult();
}

// nsIDOMCSSRule and the rule interfaces of 52's rule classes

class CSSRule52 final : public nsIDOMCSSStyleRule,
                        public nsIDOMCSSImportRule,
                        public nsIDOMCSSMediaRule,
                        public nsIDOMCSSMozDocumentRule,
                        public nsIDOMCSSSupportsRule,
                        public nsIDOMCSSFontFaceRule,
                        public nsIDOMCSSFontFeatureValuesRule,
                        public nsIDOMCSSKeyframeRule,
                        public nsIDOMCSSKeyframesRule,
                        public nsIDOMCSSPageRule,
                        public nsIDOMCSSCounterStyleRule {
 public:
  explicit CSSRule52(css::Rule* aRule) : mRule(aRule) {}

  static bool IsRuleIID(const nsIID& aIID);
  nsISupports* Cast(const nsIID& aIID);

  NS_DECL_CYCLE_COLLECTING_ISUPPORTS
  NS_DECL_CYCLE_COLLECTION_CLASS_AMBIGUOUS(CSSRule52, nsIDOMCSSStyleRule)

  // nsIDOMCSSRule
  NS_IMETHOD GetType(uint16_t* aType) override;
  NS_IMETHOD GetCssText(nsAString& aCssText) override;
  NS_IMETHOD SetCssText(const nsAString& aCssText) override;
  NS_IMETHOD GetParentStyleSheet(
      nsIDOMCSSStyleSheet** aParentStyleSheet) override;
  NS_IMETHOD GetParentRule(nsIDOMCSSRule** aParentRule) override;
  css::Rule* GetCSSRule() override;

  // nsIDOMCSSStyleRule, nsIDOMCSSPageRule, nsIDOMCSSFontFaceRule,
  // nsIDOMCSSKeyframeRule
  NS_IMETHOD GetSelectorText(nsAString& aSelectorText) override;
  NS_IMETHOD SetSelectorText(const nsAString& aSelectorText) override;
  NS_IMETHOD GetStyle(nsIDOMCSSStyleDeclaration** aStyle) override;

  // nsIDOMCSSImportRule, nsIDOMCSSMediaRule
  NS_IMETHOD GetHref(nsAString& aHref) override;
  NS_IMETHOD GetMedia(nsIDOMMediaList** aMedia) override;
  NS_IMETHOD GetStyleSheet(nsIDOMCSSStyleSheet** aStyleSheet) override;

  // nsIDOMCSSGroupingRule, nsIDOMCSSConditionRule
  NS_IMETHOD GetCssRules(nsIDOMCSSRuleList** aCssRules) override;
  NS_IMETHOD InsertRule(const nsAString& aRule, uint32_t aIndex,
                        uint32_t* aResult) override;
  NS_IMETHOD DeleteRule(uint32_t aIndex) override;
  NS_IMETHOD GetConditionText(nsAString& aConditionText) override;
  NS_IMETHOD SetConditionText(const nsAString& aConditionText) override;

  // nsIDOMCSSFontFeatureValuesRule
  NS_IMETHOD GetFontFamily(nsAString& aFontFamily) override;
  NS_IMETHOD SetFontFamily(const nsAString& aFontFamily) override;
  NS_IMETHOD GetValueText(nsAString& aValueText) override;
  NS_IMETHOD SetValueText(const nsAString& aValueText) override;

  // nsIDOMCSSKeyframeRule
  NS_IMETHOD GetKeyText(nsAString& aKeyText) override;
  NS_IMETHOD SetKeyText(const nsAString& aKeyText) override;

  // nsIDOMCSSKeyframesRule, nsIDOMCSSCounterStyleRule
  NS_IMETHOD GetName(nsAString& aName) override;
  NS_IMETHOD SetName(const nsAString& aName) override;
  NS_IMETHOD AppendRule(const nsAString& aRule) override;
  NS_IMETHOD DeleteRule(const nsAString& aKey) override;
  NS_IMETHOD FindRule(const nsAString& aKey,
                      nsIDOMCSSKeyframeRule** aResult) override;

  // nsIDOMCSSCounterStyleRule
  NS_IMETHOD GetSystem(nsAString& aValue) override;
  NS_IMETHOD SetSystem(const nsAString& aValue) override;
  NS_IMETHOD GetSymbols(nsAString& aValue) override;
  NS_IMETHOD SetSymbols(const nsAString& aValue) override;
  NS_IMETHOD GetAdditiveSymbols(nsAString& aValue) override;
  NS_IMETHOD SetAdditiveSymbols(const nsAString& aValue) override;
  NS_IMETHOD GetNegative(nsAString& aValue) override;
  NS_IMETHOD SetNegative(const nsAString& aValue) override;
  NS_IMETHOD GetPrefix(nsAString& aValue) override;
  NS_IMETHOD SetPrefix(const nsAString& aValue) override;
  NS_IMETHOD GetSuffix(nsAString& aValue) override;
  NS_IMETHOD SetSuffix(const nsAString& aValue) override;
  NS_IMETHOD GetRange(nsAString& aValue) override;
  NS_IMETHOD SetRange(const nsAString& aValue) override;
  NS_IMETHOD GetPad(nsAString& aValue) override;
  NS_IMETHOD SetPad(const nsAString& aValue) override;
  NS_IMETHOD GetSpeakAs(nsAString& aValue) override;
  NS_IMETHOD SetSpeakAs(const nsAString& aValue) override;
  NS_IMETHOD GetFallback(nsAString& aValue) override;
  NS_IMETHOD SetFallback(const nsAString& aValue) override;

 private:
  ~CSSRule52() = default;

  template <class T>
  T* As(RuleType aType) const {
    return mRule->Type() == aType ? static_cast<T*>(mRule.get()) : nullptr;
  }
  css::GroupRule* AsGroup() const {
    return mRule->IsGroupRule() ? static_cast<css::GroupRule*>(mRule.get())
                                : nullptr;
  }
  nsresult GetDescriptor(CounterStyleDescriptorId aDesc, nsAString& aValue);
  nsresult SetDescriptor(CounterStyleDescriptorId aDesc,
                         const nsAString& aValue);

  RefPtr<css::Rule> mRule;
};

NS_IMPL_CYCLE_COLLECTION(CSSRule52, mRule)
NS_IMPL_CYCLE_COLLECTING_ADDREF(CSSRule52)
NS_IMPL_CYCLE_COLLECTING_RELEASE(CSSRule52)

NS_INTERFACE_MAP_BEGIN_CYCLE_COLLECTION(CSSRule52)
  if ((foundInterface = Cast(aIID))) {
  } else
NS_INTERFACE_MAP_END_AGGREGATED(mRule)

bool CSSRule52::IsRuleIID(const nsIID& aIID) {
  return aIID.Equals(NS_GET_IID(nsIDOMCSSRule)) ||
         aIID.Equals(NS_GET_IID(nsIDOMCSSStyleRule)) ||
         aIID.Equals(NS_GET_IID(nsIDOMCSSImportRule)) ||
         aIID.Equals(NS_GET_IID(nsIDOMCSSGroupingRule)) ||
         aIID.Equals(NS_GET_IID(nsIDOMCSSConditionRule)) ||
         aIID.Equals(NS_GET_IID(nsIDOMCSSMediaRule)) ||
         aIID.Equals(NS_GET_IID(nsIDOMCSSMozDocumentRule)) ||
         aIID.Equals(NS_GET_IID(nsIDOMCSSSupportsRule)) ||
         aIID.Equals(NS_GET_IID(nsIDOMCSSFontFaceRule)) ||
         aIID.Equals(NS_GET_IID(nsIDOMCSSFontFeatureValuesRule)) ||
         aIID.Equals(NS_GET_IID(nsIDOMCSSKeyframeRule)) ||
         aIID.Equals(NS_GET_IID(nsIDOMCSSKeyframesRule)) ||
         aIID.Equals(NS_GET_IID(nsIDOMCSSPageRule)) ||
         aIID.Equals(NS_GET_IID(nsIDOMCSSCounterStyleRule));
}

#define CSSRULE52_ANSWER(_iface)              \
  if (aIID.Equals(NS_GET_IID(_iface))) {      \
    return static_cast<_iface*>(this);        \
  }                                           \
  return nullptr;

nsISupports* CSSRule52::Cast(const nsIID& aIID) {
  if (aIID.Equals(NS_GET_IID(nsIDOMCSSRule))) {
    return static_cast<nsIDOMCSSRule*>(static_cast<nsIDOMCSSStyleRule*>(this));
  }
  nsIDOMCSSConditionRule* condition = nullptr;
  nsIDOMCSSGroupingRule* grouping = nullptr;
  switch (mRule->Type()) {
    case RuleType::Style:
      CSSRULE52_ANSWER(nsIDOMCSSStyleRule)
    case RuleType::Import:
      CSSRULE52_ANSWER(nsIDOMCSSImportRule)
    case RuleType::FontFace:
      CSSRULE52_ANSWER(nsIDOMCSSFontFaceRule)
    case RuleType::Page:
      CSSRULE52_ANSWER(nsIDOMCSSPageRule)
    case RuleType::Keyframes:
      CSSRULE52_ANSWER(nsIDOMCSSKeyframesRule)
    case RuleType::Keyframe:
      CSSRULE52_ANSWER(nsIDOMCSSKeyframeRule)
    case RuleType::CounterStyle:
      CSSRULE52_ANSWER(nsIDOMCSSCounterStyleRule)
    case RuleType::FontFeatureValues:
      CSSRULE52_ANSWER(nsIDOMCSSFontFeatureValuesRule)
    case RuleType::Media:
      if (aIID.Equals(NS_GET_IID(nsIDOMCSSMediaRule))) {
        return static_cast<nsIDOMCSSMediaRule*>(this);
      }
      condition = static_cast<nsIDOMCSSMediaRule*>(this);
      break;
    case RuleType::Supports:
      if (aIID.Equals(NS_GET_IID(nsIDOMCSSSupportsRule))) {
        return static_cast<nsIDOMCSSSupportsRule*>(this);
      }
      condition = static_cast<nsIDOMCSSSupportsRule*>(this);
      break;
    case RuleType::Document:
      if (aIID.Equals(NS_GET_IID(nsIDOMCSSMozDocumentRule))) {
        return static_cast<nsIDOMCSSMozDocumentRule*>(this);
      }
      condition = static_cast<nsIDOMCSSMozDocumentRule*>(this);
      break;
    // Grouping rules 52 lacked keep the grouping interfaces 52 gave its own.
    case RuleType::Container:
      condition = static_cast<nsIDOMCSSMediaRule*>(this);
      break;
    case RuleType::LayerBlock:
    case RuleType::Scope:
    case RuleType::StartingStyle:
      grouping = static_cast<nsIDOMCSSMediaRule*>(this);
      break;
    default:
      return nullptr;
  }
  if (condition) {
    if (aIID.Equals(NS_GET_IID(nsIDOMCSSConditionRule))) {
      return condition;
    }
    grouping = condition;
  }
  if (aIID.Equals(NS_GET_IID(nsIDOMCSSGroupingRule))) {
    return grouping;
  }
  return nullptr;
}

#undef CSSRULE52_ANSWER

NS_IMETHODIMP
CSSRule52::GetType(uint16_t* aType) {
  *aType = mRule->TypeForBindings();
  return NS_OK;
}

NS_IMETHODIMP
CSSRule52::GetCssText(nsAString& aCssText) {
  nsAutoCString text;
  mRule->GetCssText(text);
  CopyUTF8toUTF16(text, aCssText);
  return NS_OK;
}

NS_IMETHODIMP
CSSRule52::SetCssText(const nsAString& aCssText) {
  mRule->SetCssText(NS_ConvertUTF16toUTF8(aCssText));
  return NS_OK;
}

NS_IMETHODIMP
CSSRule52::GetParentStyleSheet(nsIDOMCSSStyleSheet** aParentStyleSheet) {
  return Return52(mRule->GetStyleSheet(), aParentStyleSheet);
}

NS_IMETHODIMP
CSSRule52::GetParentRule(nsIDOMCSSRule** aParentRule) {
  return Return52(mRule->GetParentRule(), aParentRule);
}

css::Rule* CSSRule52::GetCSSRule() { return mRule; }

NS_IMETHODIMP
CSSRule52::GetSelectorText(nsAString& aSelectorText) {
  nsAutoCString text;
  if (auto* rule = As<CSSStyleRule>(RuleType::Style)) {
    rule->GetSelectorText(text);
  } else if (auto* page = As<CSSPageRule>(RuleType::Page)) {
    page->GetSelectorText(text);
  } else {
    return NS_ERROR_UNEXPECTED;
  }
  CopyUTF8toUTF16(text, aSelectorText);
  return NS_OK;
}

NS_IMETHODIMP
CSSRule52::SetSelectorText(const nsAString& aSelectorText) {
  NS_ConvertUTF16toUTF8 text(aSelectorText);
  if (auto* rule = As<CSSStyleRule>(RuleType::Style)) {
    rule->SetSelectorText(text);
  } else if (auto* page = As<CSSPageRule>(RuleType::Page)) {
    page->SetSelectorText(text);
  } else {
    return NS_ERROR_UNEXPECTED;
  }
  return NS_OK;
}

NS_IMETHODIMP
CSSRule52::GetStyle(nsIDOMCSSStyleDeclaration** aStyle) {
  nsICSSDeclaration* decl = nullptr;
  if (auto* rule = As<CSSStyleRule>(RuleType::Style)) {
    decl = rule->Style();
  } else if (auto* page = As<CSSPageRule>(RuleType::Page)) {
    decl = page->Style();
  } else if (auto* keyframe = As<CSSKeyframeRule>(RuleType::Keyframe)) {
    decl = keyframe->Style();
  } else if (auto* fontFace = As<CSSFontFaceRule>(RuleType::FontFace)) {
    decl = fontFace->Style();
  } else {
    return NS_ERROR_UNEXPECTED;
  }
  return Return52(decl, aStyle);
}

NS_IMETHODIMP
CSSRule52::GetHref(nsAString& aHref) {
  auto* rule = As<CSSImportRule>(RuleType::Import);
  NS_ENSURE_TRUE(rule, NS_ERROR_UNEXPECTED);
  rule->GetHref(aHref);
  return NS_OK;
}

NS_IMETHODIMP
CSSRule52::GetMedia(nsIDOMMediaList** aMedia) {
  if (auto* rule = As<CSSImportRule>(RuleType::Import)) {
    return Return52(rule->GetMedia(), aMedia);
  }
  if (auto* rule = As<CSSMediaRule>(RuleType::Media)) {
    return Return52(rule->Media(), aMedia);
  }
  return NS_ERROR_UNEXPECTED;
}

NS_IMETHODIMP
CSSRule52::GetStyleSheet(nsIDOMCSSStyleSheet** aStyleSheet) {
  auto* rule = As<CSSImportRule>(RuleType::Import);
  NS_ENSURE_TRUE(rule, NS_ERROR_UNEXPECTED);
  return Return52(rule->GetStyleSheetForBindings(), aStyleSheet);
}

NS_IMETHODIMP
CSSRule52::GetCssRules(nsIDOMCSSRuleList** aCssRules) {
  if (auto* rule = As<CSSKeyframesRule>(RuleType::Keyframes)) {
    return Return52(rule->CssRules(), aCssRules);
  }
  css::GroupRule* group = AsGroup();
  NS_ENSURE_TRUE(group, NS_ERROR_UNEXPECTED);
  return Return52(group->CssRules(), aCssRules);
}

NS_IMETHODIMP
CSSRule52::InsertRule(const nsAString& aRule, uint32_t aIndex,
                      uint32_t* aResult) {
  css::GroupRule* group = AsGroup();
  NS_ENSURE_TRUE(group, NS_ERROR_UNEXPECTED);
  ErrorResult rv;
  *aResult = group->InsertRule(NS_ConvertUTF16toUTF8(aRule), aIndex, rv);
  return rv.StealNSResult();
}

NS_IMETHODIMP
CSSRule52::DeleteRule(uint32_t aIndex) {
  css::GroupRule* group = AsGroup();
  NS_ENSURE_TRUE(group, NS_ERROR_UNEXPECTED);
  ErrorResult rv;
  group->DeleteRule(aIndex, rv);
  return rv.StealNSResult();
}

NS_IMETHODIMP
CSSRule52::GetConditionText(nsAString& aConditionText) {
  switch (mRule->Type()) {
    case RuleType::Media:
    case RuleType::Supports:
    case RuleType::Document:
    case RuleType::Container:
      break;
    default:
      return NS_ERROR_UNEXPECTED;
  }
  nsAutoCString text;
  static_cast<css::ConditionRule*>(mRule.get())->GetConditionText(text);
  CopyUTF8toUTF16(text, aConditionText);
  return NS_OK;
}

NS_IMETHODIMP
CSSRule52::SetConditionText(const nsAString& aConditionText) {
  // As in 52, only @media conditions are settable.
  auto* rule = As<CSSMediaRule>(RuleType::Media);
  if (!rule) {
    return NS_ERROR_NOT_IMPLEMENTED;
  }
  rule->Media()->SetMediaText(NS_ConvertUTF16toUTF8(aConditionText));
  return NS_OK;
}

NS_IMETHODIMP
CSSRule52::GetFontFamily(nsAString& aFontFamily) {
  auto* rule = As<CSSFontFeatureValuesRule>(RuleType::FontFeatureValues);
  NS_ENSURE_TRUE(rule, NS_ERROR_UNEXPECTED);
  nsAutoCString text;
  rule->GetFontFamily(text);
  CopyUTF8toUTF16(text, aFontFamily);
  return NS_OK;
}

NS_IMETHODIMP
CSSRule52::SetFontFamily(const nsAString& aFontFamily) {
  auto* rule = As<CSSFontFeatureValuesRule>(RuleType::FontFeatureValues);
  NS_ENSURE_TRUE(rule, NS_ERROR_UNEXPECTED);
  ErrorResult rv;
  rule->SetFontFamily(NS_ConvertUTF16toUTF8(aFontFamily), rv);
  return rv.StealNSResult();
}

NS_IMETHODIMP
CSSRule52::GetValueText(nsAString& aValueText) {
  auto* rule = As<CSSFontFeatureValuesRule>(RuleType::FontFeatureValues);
  NS_ENSURE_TRUE(rule, NS_ERROR_UNEXPECTED);
  nsAutoCString text;
  rule->GetValueText(text);
  CopyUTF8toUTF16(text, aValueText);
  return NS_OK;
}

NS_IMETHODIMP
CSSRule52::SetValueText(const nsAString& aValueText) {
  auto* rule = As<CSSFontFeatureValuesRule>(RuleType::FontFeatureValues);
  NS_ENSURE_TRUE(rule, NS_ERROR_UNEXPECTED);
  ErrorResult rv;
  rule->SetValueText(NS_ConvertUTF16toUTF8(aValueText), rv);
  return rv.StealNSResult();
}

NS_IMETHODIMP
CSSRule52::GetKeyText(nsAString& aKeyText) {
  auto* rule = As<CSSKeyframeRule>(RuleType::Keyframe);
  NS_ENSURE_TRUE(rule, NS_ERROR_UNEXPECTED);
  nsAutoCString text;
  rule->GetKeyText(text);
  CopyUTF8toUTF16(text, aKeyText);
  return NS_OK;
}

NS_IMETHODIMP
CSSRule52::SetKeyText(const nsAString& aKeyText) {
  auto* rule = As<CSSKeyframeRule>(RuleType::Keyframe);
  NS_ENSURE_TRUE(rule, NS_ERROR_UNEXPECTED);
  rule->SetKeyText(NS_ConvertUTF16toUTF8(aKeyText));
  return NS_OK;
}

NS_IMETHODIMP
CSSRule52::GetName(nsAString& aName) {
  if (auto* rule = As<CSSKeyframesRule>(RuleType::Keyframes)) {
    rule->GetName(aName);
    return NS_OK;
  }
  if (auto* rule = As<CSSCounterStyleRule>(RuleType::CounterStyle)) {
    rule->GetName(aName);
    return NS_OK;
  }
  return NS_ERROR_UNEXPECTED;
}

NS_IMETHODIMP
CSSRule52::SetName(const nsAString& aName) {
  if (auto* rule = As<CSSKeyframesRule>(RuleType::Keyframes)) {
    rule->SetName(aName);
    return NS_OK;
  }
  if (auto* rule = As<CSSCounterStyleRule>(RuleType::CounterStyle)) {
    rule->SetName(aName);
    return NS_OK;
  }
  return NS_ERROR_UNEXPECTED;
}

NS_IMETHODIMP
CSSRule52::AppendRule(const nsAString& aRule) {
  auto* rule = As<CSSKeyframesRule>(RuleType::Keyframes);
  NS_ENSURE_TRUE(rule, NS_ERROR_UNEXPECTED);
  rule->AppendRule(aRule);
  return NS_OK;
}

NS_IMETHODIMP
CSSRule52::DeleteRule(const nsAString& aKey) {
  auto* rule = As<CSSKeyframesRule>(RuleType::Keyframes);
  NS_ENSURE_TRUE(rule, NS_ERROR_UNEXPECTED);
  rule->DeleteRule(aKey);
  return NS_OK;
}

NS_IMETHODIMP
CSSRule52::FindRule(const nsAString& aKey, nsIDOMCSSKeyframeRule** aResult) {
  auto* rule = As<CSSKeyframesRule>(RuleType::Keyframes);
  NS_ENSURE_TRUE(rule, NS_ERROR_UNEXPECTED);
  return Return52(rule->FindRule(aKey), aResult);
}

nsresult CSSRule52::GetDescriptor(CounterStyleDescriptorId aDesc,
                                  nsAString& aValue) {
  auto* rule = As<CSSCounterStyleRule>(RuleType::CounterStyle);
  NS_ENSURE_TRUE(rule, NS_ERROR_UNEXPECTED);
  nsAutoCString value;
  rule->GetDescriptor(aDesc, value);
  CopyUTF8toUTF16(value, aValue);
  return NS_OK;
}

nsresult CSSRule52::SetDescriptor(CounterStyleDescriptorId aDesc,
                                  const nsAString& aValue) {
  auto* rule = As<CSSCounterStyleRule>(RuleType::CounterStyle);
  NS_ENSURE_TRUE(rule, NS_ERROR_UNEXPECTED);
  rule->SetDescriptor(aDesc, NS_ConvertUTF16toUTF8(aValue));
  return NS_OK;
}

#define CSSRULE52_DESCRIPTOR(_name)                               \
  NS_IMETHODIMP                                                   \
  CSSRule52::Get##_name(nsAString& aValue) {                      \
    return GetDescriptor(CounterStyleDescriptorId::_name, aValue); \
  }                                                               \
  NS_IMETHODIMP                                                   \
  CSSRule52::Set##_name(const nsAString& aValue) {                \
    return SetDescriptor(CounterStyleDescriptorId::_name, aValue); \
  }

CSSRULE52_DESCRIPTOR(System)
CSSRULE52_DESCRIPTOR(Symbols)
CSSRULE52_DESCRIPTOR(AdditiveSymbols)
CSSRULE52_DESCRIPTOR(Negative)
CSSRULE52_DESCRIPTOR(Prefix)
CSSRULE52_DESCRIPTOR(Suffix)
CSSRULE52_DESCRIPTOR(Range)
CSSRULE52_DESCRIPTOR(Pad)
CSSRULE52_DESCRIPTOR(SpeakAs)
CSSRULE52_DESCRIPTOR(Fallback)

#undef CSSRULE52_DESCRIPTOR

// nsIDOMCSSStyleDeclaration

class CSSDeclaration52 final : public nsIDOMCSSStyleDeclaration {
 public:
  explicit CSSDeclaration52(nsICSSDeclaration* aDecl) : mDecl(aDecl) {}

  NS_DECL_CYCLE_COLLECTING_ISUPPORTS
  NS_DECL_CYCLE_COLLECTION_CLASS(CSSDeclaration52)
  NS_DECL_NSIDOMCSSSTYLEDECLARATION

 private:
  ~CSSDeclaration52() = default;

  RefPtr<nsICSSDeclaration> mDecl;
};

NS_IMPL_CYCLE_COLLECTION(CSSDeclaration52, mDecl)
NS_IMPL_CYCLE_COLLECTING_ADDREF(CSSDeclaration52)
NS_IMPL_CYCLE_COLLECTING_RELEASE(CSSDeclaration52)

NS_INTERFACE_MAP_BEGIN_CYCLE_COLLECTION(CSSDeclaration52)
  NS_INTERFACE_MAP_ENTRY(nsIDOMCSSStyleDeclaration)
NS_INTERFACE_MAP_END_AGGREGATED(mDecl)

NS_IMETHODIMP
CSSDeclaration52::GetCssText(nsAString& aCssText) {
  nsAutoCString text;
  mDecl->GetCssText(text);
  CopyUTF8toUTF16(text, aCssText);
  return NS_OK;
}

NS_IMETHODIMP
CSSDeclaration52::SetCssText(const nsAString& aCssText) {
  ErrorResult rv;
  mDecl->SetCssText(NS_ConvertUTF16toUTF8(aCssText), nullptr, rv);
  return rv.StealNSResult();
}

NS_IMETHODIMP
CSSDeclaration52::GetPropertyValue(const nsAString& aPropertyName,
                                   nsAString& aResult) {
  nsAutoCString value;
  mDecl->GetPropertyValue(NS_ConvertUTF16toUTF8(aPropertyName), value);
  CopyUTF8toUTF16(value, aResult);
  return NS_OK;
}

NS_IMETHODIMP
CSSDeclaration52::GetPropertyCSSValue(const nsAString& aPropertyName,
                                      nsIDOMCSSValue** aResult) {
  // 153 has no CSSValue objects; 52's declarations returned null as well.
  *aResult = nullptr;
  return NS_OK;
}

NS_IMETHODIMP
CSSDeclaration52::RemoveProperty(const nsAString& aPropertyName,
                                 nsAString& aResult) {
  nsAutoCString value;
  ErrorResult rv;
  mDecl->RemoveProperty(NS_ConvertUTF16toUTF8(aPropertyName), value, rv);
  CopyUTF8toUTF16(value, aResult);
  return rv.StealNSResult();
}

NS_IMETHODIMP
CSSDeclaration52::GetPropertyPriority(const nsAString& aPropertyName,
                                      nsAString& aResult) {
  nsAutoCString priority;
  mDecl->GetPropertyPriority(NS_ConvertUTF16toUTF8(aPropertyName), priority);
  CopyUTF8toUTF16(priority, aResult);
  return NS_OK;
}

NS_IMETHODIMP
CSSDeclaration52::SetProperty(const nsAString& aPropertyName,
                              const nsAString& aValue,
                              const nsAString& aPriority) {
  ErrorResult rv;
  mDecl->SetProperty(NS_ConvertUTF16toUTF8(aPropertyName),
                     NS_ConvertUTF16toUTF8(aValue),
                     NS_ConvertUTF16toUTF8(aPriority), rv);
  return rv.StealNSResult();
}

NS_IMETHODIMP
CSSDeclaration52::GetLength(uint32_t* aLength) {
  *aLength = mDecl->Length();
  return NS_OK;
}

NS_IMETHODIMP
CSSDeclaration52::Item(uint32_t aIndex, nsAString& aResult) {
  nsAutoCString name;
  mDecl->Item(aIndex, name);
  CopyUTF8toUTF16(name, aResult);
  return NS_OK;
}

NS_IMETHODIMP
CSSDeclaration52::GetParentRule(nsIDOMCSSRule** aParentRule) {
  return Return52(mDecl->GetParentRule(), aParentRule);
}

// nsIDOMCSSRuleList

class CSSRuleList52 final : public nsIDOMCSSRuleList {
 public:
  explicit CSSRuleList52(dom::CSSRuleList* aList) : mList(aList) {}

  NS_DECL_CYCLE_COLLECTING_ISUPPORTS
  NS_DECL_CYCLE_COLLECTION_CLASS(CSSRuleList52)
  NS_DECL_NSIDOMCSSRULELIST

 private:
  ~CSSRuleList52() = default;

  RefPtr<dom::CSSRuleList> mList;
};

NS_IMPL_CYCLE_COLLECTION(CSSRuleList52, mList)
NS_IMPL_CYCLE_COLLECTING_ADDREF(CSSRuleList52)
NS_IMPL_CYCLE_COLLECTING_RELEASE(CSSRuleList52)

NS_INTERFACE_MAP_BEGIN_CYCLE_COLLECTION(CSSRuleList52)
  NS_INTERFACE_MAP_ENTRY(nsIDOMCSSRuleList)
NS_INTERFACE_MAP_END_AGGREGATED(mList)

NS_IMETHODIMP
CSSRuleList52::GetLength(uint32_t* aLength) {
  *aLength = mList->Length();
  return NS_OK;
}

NS_IMETHODIMP
CSSRuleList52::Item(uint32_t aIndex, nsIDOMCSSRule** aResult) {
  return Return52(mList->Item(aIndex), aResult);
}

// nsIDOMMediaList

class MediaList52 final : public nsIDOMMediaList {
 public:
  explicit MediaList52(dom::MediaList* aList) : mList(aList) {}

  NS_DECL_CYCLE_COLLECTING_ISUPPORTS
  NS_DECL_CYCLE_COLLECTION_CLASS(MediaList52)
  NS_DECL_NSIDOMMEDIALIST

 private:
  ~MediaList52() = default;

  RefPtr<dom::MediaList> mList;
};

NS_IMPL_CYCLE_COLLECTION(MediaList52, mList)
NS_IMPL_CYCLE_COLLECTING_ADDREF(MediaList52)
NS_IMPL_CYCLE_COLLECTING_RELEASE(MediaList52)

NS_INTERFACE_MAP_BEGIN_CYCLE_COLLECTION(MediaList52)
  NS_INTERFACE_MAP_ENTRY(nsIDOMMediaList)
NS_INTERFACE_MAP_END_AGGREGATED(mList)

NS_IMETHODIMP
MediaList52::GetMediaText(nsAString& aMediaText) {
  nsAutoCString text;
  mList->GetMediaText(text);
  CopyUTF8toUTF16(text, aMediaText);
  return NS_OK;
}

NS_IMETHODIMP
MediaList52::SetMediaText(const nsAString& aMediaText) {
  mList->SetMediaText(NS_ConvertUTF16toUTF8(aMediaText));
  return NS_OK;
}

NS_IMETHODIMP
MediaList52::GetLength(uint32_t* aLength) {
  *aLength = mList->Length();
  return NS_OK;
}

NS_IMETHODIMP
MediaList52::Item(uint32_t aIndex, nsAString& aResult) {
  nsAutoCString medium;
  mList->Item(aIndex, medium);
  CopyUTF8toUTF16(medium, aResult);
  return NS_OK;
}

NS_IMETHODIMP
MediaList52::DeleteMedium(const nsAString& aOldMedium) {
  ErrorResult rv;
  mList->DeleteMedium(NS_ConvertUTF16toUTF8(aOldMedium), rv);
  return rv.StealNSResult();
}

NS_IMETHODIMP
MediaList52::AppendMedium(const nsAString& aNewMedium) {
  ErrorResult rv;
  mList->AppendMedium(NS_ConvertUTF16toUTF8(aNewMedium), rv);
  return rv.StealNSResult();
}

}  // namespace mozilla::cssom52

namespace mozilla {

using namespace cssom52;

already_AddRefed<nsISupports> CSSOM52Tearoff(StyleSheet* aSheet,
                                             const nsIID& aIID) {
  if (aIID.Equals(NS_GET_IID(nsIDOMStyleSheet)) ||
      aIID.Equals(NS_GET_IID(nsIDOMCSSStyleSheet))) {
    // nsIDOMCSSStyleSheet derives from nsIDOMStyleSheet at offset zero.
    return AddRefed52(new StyleSheet52(aSheet));
  }
  return nullptr;
}

already_AddRefed<nsISupports> CSSOM52Tearoff(css::Rule* aRule,
                                             const nsIID& aIID) {
  if (!CSSRule52::IsRuleIID(aIID)) {
    return nullptr;
  }
  RefPtr<CSSRule52> tearoff = new CSSRule52(aRule);
  nsISupports* result = tearoff->Cast(aIID);
  if (!result) {
    return nullptr;
  }
  return AddRefed52(result);
}

already_AddRefed<nsISupports> CSSOM52Tearoff(nsICSSDeclaration* aDecl,
                                             const nsIID& aIID) {
  if (aIID.Equals(NS_GET_IID(nsIDOMCSSStyleDeclaration))) {
    return AddRefed52(new CSSDeclaration52(aDecl));
  }
  return nullptr;
}

already_AddRefed<nsISupports> CSSOM52Tearoff(dom::CSSRuleList* aList,
                                             const nsIID& aIID) {
  if (aIID.Equals(NS_GET_IID(nsIDOMCSSRuleList))) {
    return AddRefed52(new CSSRuleList52(aList));
  }
  return nullptr;
}

already_AddRefed<nsISupports> CSSOM52Tearoff(dom::MediaList* aList,
                                             const nsIID& aIID) {
  if (aIID.Equals(NS_GET_IID(nsIDOMMediaList))) {
    return AddRefed52(new MediaList52(aList));
  }
  return nullptr;
}

}  // namespace mozilla
