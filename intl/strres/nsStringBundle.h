/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef nsStringBundle_h_
#define nsStringBundle_h_

#include "mozilla/Mutex.h"
#include "nsIStringBundle.h"
#include "nsIMemoryReporter.h"
#include "nsCOMPtr.h"
#include "nsString.h"
#include "nsCOMArray.h"

class nsIPersistentProperties153;

// Serves the 52 nsIStringBundle members from the 153 ones.
class nsStringBundle52Adapter : public nsIStringBundle,
                                public nsIStringBundle52 {
 public:
  NS_IMETHOD QueryInterface(REFNSIID aIID, void** aResult) override = 0;
  NS_IMETHOD_(MozExternalRefCountType) AddRef() override = 0;
  NS_IMETHOD_(MozExternalRefCountType) Release() override = 0;

  using nsIStringBundle::FormatStringFromName;
  using nsIStringBundle::GetStringFromID;
  using nsIStringBundle::GetStringFromName;

  NS_IMETHOD GetStringFromID(int32_t aID, char16_t** _retval) override;
  NS_IMETHOD GetStringFromName(const char16_t* aName,
                               char16_t** _retval) override;
  NS_IMETHOD FormatStringFromID(int32_t aID, const char16_t** aParams,
                                uint32_t aLength, char16_t** _retval) override;
  NS_IMETHOD FormatStringFromName(const char16_t* aName,
                                  const char16_t** aParams, uint32_t aLength,
                                  char16_t** _retval) override;
};

class nsStringBundleBase : public nsStringBundle52Adapter,
                           public nsIMemoryReporter {
 public:
  MOZ_DEFINE_MALLOC_SIZE_OF(MallocSizeOf)

  nsresult ParseProperties(nsIPersistentProperties153**);

  NS_DECL_THREADSAFE_ISUPPORTS
  NS_DECL_NSISTRINGBUNDLE
  NS_DECL_NSIMEMORYREPORTER

  using nsStringBundle52Adapter::FormatStringFromName;
  using nsStringBundle52Adapter::GetStringFromID;
  using nsStringBundle52Adapter::GetStringFromName;

  virtual nsresult LoadProperties() = 0;

  const nsCString& BundleURL() const { return mPropertiesURL; }

  // Returns true if this bundle has more than one reference. If it has only
  // a single reference, it is assumed to be held alive by the bundle cache.
  bool IsShared() const { return mRefCnt > 1; }

  static nsStringBundleBase* Cast(nsIStringBundle* aBundle) {
    return static_cast<nsStringBundleBase*>(aBundle);
  }

  template <typename T, typename... Args>
  static already_AddRefed<T> Create(Args... args);

 protected:
  nsStringBundleBase(const char* aURLSpec);

  virtual ~nsStringBundleBase();

  virtual nsresult GetStringImpl(const nsACString& aName,
                                 nsAString& aResult) = 0;

  virtual nsresult GetSimpleEnumerationImpl(nsISimpleEnumerator** elements) = 0;

  void RegisterMemoryReporter();

  nsCString mPropertiesURL;
  mozilla::Mutex mMutex MOZ_UNANNOTATED;
  bool mAttemptedLoad;
  bool mLoaded;

 public:
  static nsresult FormatString(const char16_t* formatStr,
                               const nsTArray<nsString>& aParams,
                               nsAString& aResult);
};

class nsStringBundle : public nsStringBundleBase {
 public:
  NS_DECL_ISUPPORTS_INHERITED

  nsCOMPtr<nsIPersistentProperties153> mProps;

  nsresult LoadProperties() override;

  size_t SizeOfIncludingThis(mozilla::MallocSizeOf aMallocSizeOf) override;

 protected:
  friend class nsStringBundleBase;

  explicit nsStringBundle(const char* aURLSpec);

  virtual ~nsStringBundle();

  nsresult GetStringImpl(const nsACString& aName, nsAString& aResult) override;

  nsresult GetSimpleEnumerationImpl(nsISimpleEnumerator** elements) override;
};

#endif
