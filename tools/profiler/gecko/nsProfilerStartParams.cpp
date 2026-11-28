/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "nsProfilerStartParams.h"
#include "ipc/IPCMessageUtils.h"
#include "mozilla/ProfilerState.h"

NS_IMPL_ISUPPORTS(nsProfilerStartParams, nsIProfilerStartParams,
                  nsIProfilerStartParams153)

nsProfilerStartParams::nsProfilerStartParams(
    uint32_t aEntries, const mozilla::Maybe<double>& aDuration,
    double aInterval, uint32_t aFeatures, nsTArray<nsCString>&& aFilters,
    uint64_t aActiveTabID)
    : mEntries(aEntries),
      mDuration(aDuration),
      mInterval(aInterval),
      mFeatures(aFeatures),
      mFilters(std::move(aFilters)),
      mActiveTabID(aActiveTabID) {
#define APPEND_IF_SET(n_, str_, Name_, desc_)    \
  if (ProfilerFeature::Has##Name_(aFeatures)) { \
    mFeatureNames.AppendElement(str_);          \
  }
  PROFILER_FOR_EACH_FEATURE(APPEND_IF_SET)
#undef APPEND_IF_SET
}

nsProfilerStartParams::~nsProfilerStartParams() = default;

NS_IMETHODIMP
nsProfilerStartParams::GetEntries(uint32_t* aEntries) {
  NS_ENSURE_ARG_POINTER(aEntries);
  *aEntries = mEntries;
  return NS_OK;
}

NS_IMETHODIMP
nsProfilerStartParams::SetEntries(uint32_t aEntries) {
  mEntries = aEntries;
  return NS_OK;
}

NS_IMETHODIMP
nsProfilerStartParams::GetDuration(double* aDuration) {
  NS_ENSURE_ARG_POINTER(aDuration);
  if (mDuration) {
    *aDuration = *mDuration;
  } else {
    *aDuration = 0;
  }
  return NS_OK;
}

NS_IMETHODIMP
nsProfilerStartParams::GetInterval(double* aInterval) {
  NS_ENSURE_ARG_POINTER(aInterval);
  *aInterval = mInterval;
  return NS_OK;
}

NS_IMETHODIMP
nsProfilerStartParams::SetInterval(double aInterval) {
  mInterval = aInterval;
  return NS_OK;
}

NS_IMETHODIMP
nsProfilerStartParams::GetFeatures(uint32_t* aFeatures) {
  NS_ENSURE_ARG_POINTER(aFeatures);
  *aFeatures = mFeatures;
  return NS_OK;
}

const nsTArray<nsCString>& nsProfilerStartParams::GetFilters() {
  return mFilters;
}

const nsTArray<nsCString>& nsProfilerStartParams::GetFeatures() {
  return mFeatureNames;
}

const nsTArray<nsCString>& nsProfilerStartParams::GetThreadFilterNames() {
  return mFilters;
}

NS_IMETHODIMP
nsProfilerStartParams::GetActiveTabID(uint64_t* aActiveTabID) {
  NS_ENSURE_ARG_POINTER(aActiveTabID);
  *aActiveTabID = mActiveTabID;
  return NS_OK;
}
