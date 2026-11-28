/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "CacheLog.h"
#include "CacheStorage.h"
#include "CacheStorageService.h"
#include "CacheEntry.h"
#include "CacheObserver.h"

#include "nsICacheEntryDoomCallback.h"
#include "nsICacheEntryOpenCallback.h"
#include "nsICacheStorageVisitor.h"

#include "nsIURI.h"
#include "nsNetUtil.h"

namespace mozilla::net {

namespace {

// Wraps a 52 nsICacheEntryOpenCallback so the cache can deliver 153 entries to
// it; no application cache exists, so the 52 aApplicationCache is null.
class OpenCallback52Wrapper final : public nsICacheEntryOpenCallback153 {
 public:
  NS_DECL_THREADSAFE_ISUPPORTS
  NS_DECL_NSICACHEENTRYOPENCALLBACK153

  explicit OpenCallback52Wrapper(nsICacheEntryOpenCallback* aCallback)
      : mCallback(aCallback) {}

 private:
  ~OpenCallback52Wrapper() = default;

  nsCOMPtr<nsICacheEntryOpenCallback> mCallback;
};

NS_IMPL_ISUPPORTS(OpenCallback52Wrapper, nsICacheEntryOpenCallback153)

NS_IMETHODIMP OpenCallback52Wrapper::OnCacheEntryCheck(nsICacheEntry153* aEntry,
                                                       uint32_t* aResult) {
  nsCOMPtr<nsICacheEntry> entry = do_QueryInterface(aEntry);
  return mCallback->OnCacheEntryCheck(entry, nullptr, aResult);
}

NS_IMETHODIMP OpenCallback52Wrapper::OnCacheEntryAvailable(
    nsICacheEntry153* aEntry, bool aNew, nsresult aResult) {
  nsCOMPtr<nsICacheEntry> entry = do_QueryInterface(aEntry);
  return mCallback->OnCacheEntryAvailable(entry, aNew, nullptr, aResult);
}

// Wraps a 52 nsICacheStorageVisitor for the 153 storage walk.
class StorageVisitor52Wrapper final : public nsICacheStorageVisitor153 {
 public:
  NS_DECL_THREADSAFE_ISUPPORTS
  NS_DECL_NSICACHESTORAGEVISITOR153

  explicit StorageVisitor52Wrapper(nsICacheStorageVisitor* aVisitor)
      : mVisitor(aVisitor) {}

 private:
  ~StorageVisitor52Wrapper() = default;

  nsCOMPtr<nsICacheStorageVisitor> mVisitor;
};

NS_IMPL_ISUPPORTS(StorageVisitor52Wrapper, nsICacheStorageVisitor153)

NS_IMETHODIMP StorageVisitor52Wrapper::OnCacheStorageInfo(
    uint32_t aEntryCount, uint64_t aConsumption, uint64_t aCapacity,
    nsIFile* aDiskDirectory) {
  return mVisitor->OnCacheStorageInfo(aEntryCount, aConsumption, aCapacity,
                                      aDiskDirectory);
}

NS_IMETHODIMP StorageVisitor52Wrapper::OnCacheEntryInfo(
    nsIURI* aURI, const nsACString& aIdEnhance, int64_t aDataSize,
    int64_t aAltDataSize, uint32_t aFetchCount, uint32_t aLastModifiedTime,
    uint32_t aExpirationTime, bool aPinned, nsILoadContextInfo* aInfo) {
  return mVisitor->OnCacheEntryInfo(aURI, aIdEnhance, aDataSize,
                                    int32_t(aFetchCount), aLastModifiedTime,
                                    aExpirationTime, aPinned);
}

NS_IMETHODIMP StorageVisitor52Wrapper::OnCacheEntryVisitCompleted() {
  return mVisitor->OnCacheEntryVisitCompleted();
}

}  // namespace

NS_IMPL_ISUPPORTS(CacheStorage, nsICacheStorage, nsICacheStorage153)

CacheStorage::CacheStorage(nsILoadContextInfo* aInfo, bool aAllowDisk,
                           bool aSkipSizeCheck, bool aPinning)
    : mLoadContextInfo(aInfo ? GetLoadContextInfo(aInfo) : nullptr),
      mWriteToDisk(aAllowDisk),
      mSkipSizeCheck(aSkipSizeCheck),
      mPinning(aPinning) {}

NS_IMETHODIMP CacheStorage::AsyncOpenURI(
    nsIURI* aURI, const nsACString& aIdExtension, uint32_t aFlags,
    nsICacheEntryOpenCallback153* aCallback) {
  NS_ENSURE_ARG(aURI);

  nsresult rv;

  nsCOMPtr<nsIURI> noRefURI;
  rv = NS_GetURIWithoutRef(aURI, getter_AddRefs(noRefURI));
  NS_ENSURE_SUCCESS(rv, rv);

  nsAutoCString asciiSpec;
  rv = noRefURI->GetAsciiSpec(asciiSpec);
  NS_ENSURE_SUCCESS(rv, rv);

  return AsyncOpenURIString(asciiSpec, aIdExtension, aFlags, aCallback);
}

NS_IMETHODIMP CacheStorage::AsyncOpenURIString(
    const nsACString& aURI, const nsACString& aIdExtension, uint32_t aFlags,
    nsICacheEntryOpenCallback153* aCallback) {
  if (!CacheStorageService::Self()) return NS_ERROR_NOT_INITIALIZED;

  if (MOZ_UNLIKELY(!CacheObserver::UseDiskCache()) && mWriteToDisk &&
      !(aFlags & nsICacheStorage153::OPEN_INTERCEPTED)) {
    aCallback->OnCacheEntryAvailable(nullptr, false, NS_ERROR_NOT_AVAILABLE);
    return NS_OK;
  }

  if (MOZ_UNLIKELY(!CacheObserver::UseMemoryCache()) && !mWriteToDisk &&
      !(aFlags & nsICacheStorage153::OPEN_INTERCEPTED)) {
    aCallback->OnCacheEntryAvailable(nullptr, false, NS_ERROR_NOT_AVAILABLE);
    return NS_OK;
  }

  NS_ENSURE_ARG(aCallback);

  RefPtr<CacheEntryHandle> entry;
  nsresult rv = CacheStorageService::Self()->AddStorageEntry(
      this, aURI, aIdExtension, aFlags, getter_AddRefs(entry));
  if (NS_FAILED(rv)) {
    aCallback->OnCacheEntryAvailable(nullptr, false, rv);
    return NS_OK;
  }

  // May invoke the callback synchronously
  entry->Entry()->AsyncOpen(aCallback, aFlags);

  return NS_OK;
}

NS_IMETHODIMP CacheStorage::AsyncOpenURI(nsIURI* aURI,
                                         const nsACString& aIdExtension,
                                         uint32_t aFlags,
                                         nsICacheEntryOpenCallback* aCallback) {
  NS_ENSURE_ARG(aCallback);

  RefPtr<OpenCallback52Wrapper> callback =
      new OpenCallback52Wrapper(aCallback);
  return AsyncOpenURI(aURI, aIdExtension, aFlags,
                      static_cast<nsICacheEntryOpenCallback153*>(callback));
}

NS_IMETHODIMP CacheStorage::OpenTruncate(nsIURI* aURI,
                                         const nsACString& aIdExtension,
                                         nsICacheEntry** _retval) {
  nsCOMPtr<nsICacheEntry153> entry;
  nsresult rv = OpenTruncate(aURI, aIdExtension, getter_AddRefs(entry));
  NS_ENSURE_SUCCESS(rv, rv);

  nsCOMPtr<nsICacheEntry> entry52 = do_QueryInterface(entry);
  entry52.forget(_retval);
  return NS_OK;
}

NS_IMETHODIMP CacheStorage::OpenTruncate(nsIURI* aURI,
                                         const nsACString& aIdExtension,
                                         nsICacheEntry153** aCacheEntry) {
  if (!CacheStorageService::Self()) return NS_ERROR_NOT_INITIALIZED;

  nsresult rv;

  nsCOMPtr<nsIURI> noRefURI;
  rv = NS_GetURIWithoutRef(aURI, getter_AddRefs(noRefURI));
  NS_ENSURE_SUCCESS(rv, rv);

  nsAutoCString asciiSpec;
  rv = noRefURI->GetAsciiSpec(asciiSpec);
  NS_ENSURE_SUCCESS(rv, rv);

  RefPtr<CacheEntryHandle> handle;
  rv = CacheStorageService::Self()->AddStorageEntry(
      this, asciiSpec, aIdExtension,
      nsICacheStorage153::OPEN_TRUNCATE,  // replace any existing one
      getter_AddRefs(handle));
  NS_ENSURE_SUCCESS(rv, rv);

  // Just open w/o callback, similar to nsICacheEntry.recreate().
  handle->Entry()->AsyncOpen(nullptr, nsICacheStorage153::OPEN_TRUNCATE);

  // Return a write handler, consumer is supposed to fill in the entry.
  RefPtr<CacheEntryHandle> writeHandle = handle->Entry()->NewWriteHandle();
  writeHandle.forget(aCacheEntry);

  return NS_OK;
}

NS_IMETHODIMP CacheStorage::Exists(nsIURI* aURI, const nsACString& aIdExtension,
                                   bool* aResult) {
  NS_ENSURE_ARG(aURI);
  NS_ENSURE_ARG(aResult);

  if (!CacheStorageService::Self()) return NS_ERROR_NOT_INITIALIZED;

  nsresult rv;

  nsCOMPtr<nsIURI> noRefURI;
  rv = NS_GetURIWithoutRef(aURI, getter_AddRefs(noRefURI));
  NS_ENSURE_SUCCESS(rv, rv);

  nsAutoCString asciiSpec;
  rv = noRefURI->GetAsciiSpec(asciiSpec);
  NS_ENSURE_SUCCESS(rv, rv);

  return CacheStorageService::Self()->CheckStorageEntry(this, asciiSpec,
                                                        aIdExtension, aResult);
}

NS_IMETHODIMP
CacheStorage::GetCacheIndexEntryAttrs(nsIURI* aURI,
                                      const nsACString& aIdExtension,
                                      bool* aHasAltData, uint32_t* aSizeInKB) {
  NS_ENSURE_ARG(aURI);
  NS_ENSURE_ARG(aHasAltData);
  NS_ENSURE_ARG(aSizeInKB);
  if (!CacheStorageService::Self()) {
    return NS_ERROR_NOT_INITIALIZED;
  }

  nsresult rv;

  nsCOMPtr<nsIURI> noRefURI;
  rv = NS_GetURIWithoutRef(aURI, getter_AddRefs(noRefURI));
  NS_ENSURE_SUCCESS(rv, rv);

  nsAutoCString asciiSpec;
  rv = noRefURI->GetAsciiSpec(asciiSpec);
  NS_ENSURE_SUCCESS(rv, rv);

  return CacheStorageService::Self()->GetCacheIndexEntryAttrs(
      this, asciiSpec, aIdExtension, aHasAltData, aSizeInKB);
}

NS_IMETHODIMP CacheStorage::AsyncDoomURI(nsIURI* aURI,
                                         const nsACString& aIdExtension,
                                         nsICacheEntryDoomCallback* aCallback) {
  if (!CacheStorageService::Self()) return NS_ERROR_NOT_INITIALIZED;

  nsresult rv;

  nsCOMPtr<nsIURI> noRefURI;
  rv = NS_GetURIWithoutRef(aURI, getter_AddRefs(noRefURI));
  NS_ENSURE_SUCCESS(rv, rv);

  nsAutoCString asciiSpec;
  rv = noRefURI->GetAsciiSpec(asciiSpec);
  NS_ENSURE_SUCCESS(rv, rv);

  rv = CacheStorageService::Self()->DoomStorageEntry(this, asciiSpec,
                                                     aIdExtension, aCallback);
  NS_ENSURE_SUCCESS(rv, rv);

  return NS_OK;
}

NS_IMETHODIMP CacheStorage::AsyncEvictStorage(
    nsICacheEntryDoomCallback* aCallback) {
  if (!CacheStorageService::Self()) return NS_ERROR_NOT_INITIALIZED;

  nsresult rv =
      CacheStorageService::Self()->DoomStorageEntries(this, aCallback);
  NS_ENSURE_SUCCESS(rv, rv);

  return NS_OK;
}

NS_IMETHODIMP CacheStorage::AsyncVisitStorage(nsICacheStorageVisitor* aVisitor,
                                              bool aVisitEntries) {
  NS_ENSURE_ARG(aVisitor);

  RefPtr<StorageVisitor52Wrapper> visitor =
      new StorageVisitor52Wrapper(aVisitor);
  return AsyncVisitStorage(static_cast<nsICacheStorageVisitor153*>(visitor),
                           aVisitEntries);
}

NS_IMETHODIMP CacheStorage::AsyncVisitStorage(
    nsICacheStorageVisitor153* aVisitor, bool aVisitEntries) {
  LOG(("CacheStorage::AsyncVisitStorage [this=%p, cb=%p, disk=%d]", this,
       aVisitor, (bool)mWriteToDisk));
  if (!CacheStorageService::Self()) return NS_ERROR_NOT_INITIALIZED;

  nsresult rv = CacheStorageService::Self()->WalkStorageEntries(
      this, aVisitEntries, aVisitor);
  NS_ENSURE_SUCCESS(rv, rv);

  return NS_OK;
}

}  // namespace mozilla::net
