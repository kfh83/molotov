/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "nsFontFace.h"

#include "mozilla/dom/CSSFontFaceRule.h"
#include "mozilla/dom/InspectorFontFace.h"
#include "nsIDOMCSSFontFaceRule.h"

using namespace mozilla;
using namespace mozilla::dom;

nsFontFace::nsFontFace(UniquePtr<InspectorFontFace> aFace)
    : mFace(std::move(aFace)) {}

nsFontFace::~nsFontFace() = default;

NS_IMPL_ISUPPORTS(nsFontFace, nsIDOMFontFace)

NS_IMETHODIMP
nsFontFace::GetFromFontGroup(bool* aFromFontGroup) {
  *aFromFontGroup = mFace->FromFontGroup();
  return NS_OK;
}

NS_IMETHODIMP
nsFontFace::GetFromLanguagePrefs(bool* aFromLanguagePrefs) {
  *aFromLanguagePrefs = mFace->FromLanguagePrefs();
  return NS_OK;
}

NS_IMETHODIMP
nsFontFace::GetFromSystemFallback(bool* aFromSystemFallback) {
  *aFromSystemFallback = mFace->FromSystemFallback();
  return NS_OK;
}

NS_IMETHODIMP
nsFontFace::GetName(nsAString& aName) {
  aName.Truncate();
  mFace->GetName(aName);
  return NS_OK;
}

NS_IMETHODIMP
nsFontFace::GetCSSFamilyName(nsAString& aCSSFamilyName) {
  aCSSFamilyName.Truncate();
  mFace->GetCSSFamilyName(aCSSFamilyName);
  return NS_OK;
}

NS_IMETHODIMP
nsFontFace::GetRule(nsIDOMCSSFontFaceRule** aRule) {
  *aRule = nullptr;
  if (CSSFontFaceRule* rule = mFace->GetRule()) {
    nsCOMPtr<nsIDOMCSSFontFaceRule> domRule =
        do_QueryInterface(static_cast<css::Rule*>(rule));
    domRule.forget(aRule);
  }
  return NS_OK;
}

NS_IMETHODIMP
nsFontFace::GetSrcIndex(int32_t* aSrcIndex) {
  *aSrcIndex = mFace->SrcIndex();
  return NS_OK;
}

NS_IMETHODIMP
nsFontFace::GetURI(nsAString& aURI) {
  mFace->GetURI(aURI);
  return NS_OK;
}

NS_IMETHODIMP
nsFontFace::GetLocalName(nsAString& aLocalName) {
  mFace->GetLocalName(aLocalName);
  return NS_OK;
}

NS_IMETHODIMP
nsFontFace::GetFormat(nsAString& aFormat) {
  mFace->GetFormat(aFormat);
  return NS_OK;
}

NS_IMETHODIMP
nsFontFace::GetMetadata(nsAString& aMetadata) {
  mFace->GetMetadata(aMetadata);
  return NS_OK;
}
