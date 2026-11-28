/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "nsStringBundleTextOverride.h"

#include "nsAppDirectoryServiceDefs.h"
#include "nsDirectoryServiceUtils.h"
#include "nsIFile.h"
#include "nsIInputStream.h"
#include "nsNetUtil.h"
#include "nsPersistentProperties.h"
#include "nsSimpleEnumerator.h"
#include "nsString.h"

// Wraps an nsIPropertyElement and cuts the leading URL from its key.
class URLPropertyElement final : public nsIPropertyElement {
 public:
  URLPropertyElement(nsIPropertyElement* aRealElement, uint32_t aURLLength)
      : mRealElement(aRealElement), mURLLength(aURLLength) {}

  NS_DECL_ISUPPORTS
  NS_DECL_NSIPROPERTYELEMENT

 private:
  nsCOMPtr<nsIPropertyElement> mRealElement;
  uint32_t mURLLength;

  ~URLPropertyElement() = default;
};

NS_IMPL_ISUPPORTS(URLPropertyElement, nsIPropertyElement)

NS_IMETHODIMP
URLPropertyElement::GetKey(nsACString& aKey) {
  nsresult rv = mRealElement->GetKey(aKey);
  if (NS_FAILED(rv)) return rv;

  aKey.Cut(0, mURLLength);
  return NS_OK;
}

NS_IMETHODIMP
URLPropertyElement::GetValue(nsAString& aValue) {
  return mRealElement->GetValue(aValue);
}

NS_IMETHODIMP
URLPropertyElement::SetKey(const nsACString& aKey) {
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP
URLPropertyElement::SetValue(const nsAString& aValue) {
  return mRealElement->SetValue(aValue);
}

// Enumerates only the elements prefixed with a particular url.
class nsPropertyEnumeratorByURL final : public nsSimpleEnumerator {
 public:
  nsPropertyEnumeratorByURL(const nsACString& aURL,
                            nsISimpleEnumerator* aOuter)
      : mOuter(aOuter), mURL(aURL) {
    // persistent properties uses ":" as a delimiter, so escape it
    mURL.ReplaceSubstring(":", "%3A");
    // there is always a # between the url and the real key
    mURL.Append('#');
  }

  NS_DECL_NSISIMPLEENUMERATOR

  const nsID& DefaultInterface() override {
    return NS_GET_IID(nsIPropertyElement);
  }

 private:
  nsCOMPtr<nsISimpleEnumerator> mOuter;
  nsCOMPtr<nsIPropertyElement> mCurrent;
  nsCString mURL;

  ~nsPropertyEnumeratorByURL() = default;
};

NS_IMPL_ISUPPORTS(nsStringBundleTextOverride, nsIStringBundleOverride)

nsresult nsStringBundleTextOverride::Init() {
  nsCOMPtr<nsIFile> customStringsFile;
  nsresult rv = NS_GetSpecialDirectory(NS_APP_CHROME_DIR,
                                       getter_AddRefs(customStringsFile));
  if (NS_FAILED(rv)) return rv;

  // bail if not found - this will cause the service creation to fail
  customStringsFile->AppendNative("custom-strings.txt"_ns);

  bool exists;
  rv = customStringsFile->Exists(&exists);
  if (NS_FAILED(rv) || !exists) return NS_ERROR_FAILURE;

  NS_WARNING("Using custom-strings.txt to override string bundles.");
  // Keys are in the form chrome://package/locale/foo.properties#keyname

  nsCOMPtr<nsIInputStream> in;
  rv = NS_NewLocalFileInputStream(getter_AddRefs(in), customStringsFile);
  NS_ENSURE_SUCCESS(rv, rv);

  RefPtr<nsPersistentProperties> values = new nsPersistentProperties();
  rv = values->Load(in);
  NS_ENSURE_SUCCESS(rv, rv);
  mValues = values.forget();
  return NS_OK;
}

NS_IMETHODIMP
nsStringBundleTextOverride::GetStringFromName(const nsACString& aURL,
                                              const nsACString& key,
                                              nsAString& aResult) {
  nsAutoCString combinedURL(aURL + "#"_ns + key);
  combinedURL.ReplaceSubstring(":", "%3A");
  return mValues->GetStringProperty(combinedURL, aResult);
}

NS_IMETHODIMP
nsStringBundleTextOverride::EnumerateKeysInBundle(
    const nsACString& aURL, nsISimpleEnumerator** aResult) {
  nsCOMPtr<nsISimpleEnumerator> enumerator;
  nsresult rv = mValues->Enumerate(getter_AddRefs(enumerator));
  NS_ENSURE_SUCCESS(rv, rv);

  RefPtr<nsPropertyEnumeratorByURL> propEnum =
      new nsPropertyEnumeratorByURL(aURL, enumerator);
  propEnum.forget(aResult);
  return NS_OK;
}

NS_IMETHODIMP
nsPropertyEnumeratorByURL::GetNext(nsISupports** aResult) {
  if (!mCurrent) return NS_ERROR_UNEXPECTED;

  RefPtr<URLPropertyElement> element =
      new URLPropertyElement(mCurrent, mURL.Length());
  element.forget(aResult);

  // release it so we don't return it twice
  mCurrent = nullptr;
  return NS_OK;
}

NS_IMETHODIMP
nsPropertyEnumeratorByURL::HasMoreElements(bool* aResult) {
  if (mCurrent) {
    *aResult = true;
    return NS_OK;
  }

  bool hasMore;
  mOuter->HasMoreElements(&hasMore);
  while (hasMore) {
    nsCOMPtr<nsISupports> supports;
    mOuter->GetNext(getter_AddRefs(supports));

    mCurrent = do_QueryInterface(supports);
    if (mCurrent) {
      nsAutoCString curKey;
      mCurrent->GetKey(curKey);
      if (StringBeginsWith(curKey, mURL)) break;
      mCurrent = nullptr;
    }

    mOuter->HasMoreElements(&hasMore);
  }

  *aResult = !!mCurrent;
  return NS_OK;
}
