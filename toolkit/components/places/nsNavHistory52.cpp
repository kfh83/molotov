/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "nsNavHistory52.h"

#include "Database.h"
#include "Helpers.h"
#include "mozilla/ClearOnShutdown.h"
#include "mozilla/StaticPtr.h"
#include "mozilla/dom/PlacesFavicon.h"
#include "mozilla/dom/PlacesObservers.h"
#include "mozilla/dom/PlacesVisit.h"
#include "mozilla/dom/PlacesVisitRemoved.h"
#include "mozilla/dom/PlacesVisitTitle.h"
#include "mozIStorageStatement.h"
#include "mozStorageHelper.h"
#include "nsMaybeWeakPtr.h"
#include "nsNavHistory.h"
#include "nsNetUtil.h"
#include "nsThreadUtils.h"
#include "nsQueryObject.h"

using namespace mozilla;
using namespace mozilla::dom;
using namespace mozilla::places;

namespace {

// Hands out the 52 twin of a 153 object.
template <class T52>
nsresult Out52(nsISupports* aObject, T52** aResult) {
  NS_ENSURE_ARG_POINTER(aResult);
  nsCOMPtr<T52> result = do_QueryInterface(aObject);
  result.forget(aResult);
  return NS_OK;
}

template <class T52>
nsCOMPtr<T52> To52(nsISupports* aObject) {
  return do_QueryInterface(aObject);
}

already_AddRefed<nsNavHistoryQuery> QueryFrom52(nsINavHistoryQuery52* aQuery) {
  nsCOMPtr<nsINavHistoryQuery> query = do_QueryInterface(aQuery);
  RefPtr<nsNavHistoryQuery> result = do_QueryObject(query);
  return result.forget();
}

already_AddRefed<nsNavHistoryQueryOptions> OptionsFrom52(
    nsINavHistoryQueryOptions52* aOptions) {
  nsCOMPtr<nsINavHistoryQueryOptions> options = do_QueryInterface(aOptions);
  RefPtr<nsNavHistoryQueryOptions> result = do_QueryObject(options);
  return result.forget();
}

nsresult FolderIdToGuid(int64_t aId, nsACString& aGuid) {
  RefPtr<Database> db = Database::GetDatabase();
  NS_ENSURE_STATE(db);
  nsCOMPtr<mozIStorageStatement> stmt =
      db->GetStatement("SELECT guid FROM moz_bookmarks WHERE id = :item_id");
  NS_ENSURE_STATE(stmt);
  mozStorageStatementScoper scoper(stmt);
  nsresult rv = stmt->BindInt64ByName("item_id"_ns, aId);
  NS_ENSURE_SUCCESS(rv, rv);
  bool hasResult = false;
  rv = stmt->ExecuteStep(&hasResult);
  NS_ENSURE_SUCCESS(rv, rv);
  if (!hasResult) {
    return NS_ERROR_INVALID_ARG;
  }
  return stmt->GetUTF8String(0, aGuid);
}

nsresult GuidToFolderId(const nsACString& aGuid, int64_t* aId) {
  RefPtr<Database> db = Database::GetDatabase();
  NS_ENSURE_STATE(db);
  nsCOMPtr<mozIStorageStatement> stmt =
      db->GetStatement("SELECT id FROM moz_bookmarks WHERE guid = :guid");
  NS_ENSURE_STATE(stmt);
  mozStorageStatementScoper scoper(stmt);
  nsresult rv = stmt->BindUTF8StringByName("guid"_ns, aGuid);
  NS_ENSURE_SUCCESS(rv, rv);
  bool hasResult = false;
  rv = stmt->ExecuteStep(&hasResult);
  NS_ENSURE_SUCCESS(rv, rv);
  if (!hasResult) {
    return NS_ERROR_INVALID_ARG;
  }
  *aId = stmt->AsInt64(0);
  return NS_OK;
}

// 52 identified folders by item id. A folder that doesn't exist keeps its id
// as the parent value, which matches nothing, as the id matched nothing in 52.
void FolderIdsToGuids(const int64_t* aFolders, uint32_t aCount,
                      nsTArray<nsCString>& aGuids) {
  for (uint32_t i = 0; i < aCount; ++i) {
    nsAutoCString guid;
    if (NS_FAILED(FolderIdToGuid(aFolders[i], guid))) {
      guid.AppendInt(aFolders[i]);
    }
    aGuids.AppendElement(guid);
  }
}

void GuidsToFolderIds(const nsTArray<nsCString>& aGuids,
                      nsTArray<int64_t>& aIds) {
  for (const nsCString& guid : aGuids) {
    int64_t id = -1;
    if (NS_FAILED(GuidToFolderId(guid, &id))) {
      nsresult rv;
      id = guid.ToInteger64(&rv);
      if (NS_FAILED(rv)) {
        continue;
      }
    }
    aIds.AppendElement(id);
  }
}

// 52's nsINavHistoryObserver list, fed from the Places events 153 fires
// instead of history observer calls.
class HistoryObservers52 final : public INativePlacesEventCallback {
 public:
  NS_INLINE_DECL_REFCOUNTING(HistoryObservers52, override)

  static HistoryObservers52* Get() {
    if (!sInstance) {
      sInstance = new HistoryObservers52();
      ClearOnShutdown(&sInstance);
    }
    return sInstance;
  }

  nsresult Add(nsINavHistoryObserver* aObserver, bool aOwnsWeak) {
    NS_ENSURE_ARG(aObserver);
    nsresult rv = mObservers.AppendWeakElementUnlessExists(aObserver, aOwnsWeak);
    NS_ENSURE_SUCCESS(rv, rv);
    if (!mListening) {
      PlacesObservers::AddListener(Events(), this);
      mListening = true;
    }
    return NS_OK;
  }

  nsresult Remove(nsINavHistoryObserver* aObserver) {
    NS_ENSURE_ARG(aObserver);
    return mObservers.RemoveWeakElement(aObserver);
  }

  void GetObservers(nsCOMArray<nsINavHistoryObserver>& aObservers) {
    for (uint32_t i = 0; i < mObservers.Length(); ++i) {
      nsCOMPtr<nsINavHistoryObserver> observer =
          mObservers.ElementAt(i).GetValue();
      if (observer) {
        aObservers.AppendElement(observer);
      }
    }
  }

  void BeginBatch() {
    if (mBatchDepth++ == 0) {
      ENUMERATE_WEAKARRAY(mObservers, nsINavHistoryObserver,
                          OnBeginUpdateBatch())
    }
  }

  void EndBatch() {
    if (mBatchDepth > 0 && --mBatchDepth == 0) {
      ENUMERATE_WEAKARRAY(mObservers, nsINavHistoryObserver,
                          OnEndUpdateBatch())
    }
  }

  void HandlePlacesEvent(const PlacesEventSequence& aEvents) override {
    for (const auto& event : aEvents) {
      switch (event->Type()) {
        case PlacesEventType::Page_visited: {
          const PlacesVisit* visit = event->AsPlacesVisit();
          nsCOMPtr<nsIURI> uri;
          if (!visit || NS_FAILED(NS_NewURI(getter_AddRefs(uri), visit->mUrl))) {
            break;
          }
          ENUMERATE_WEAKARRAY(
              mObservers, nsINavHistoryObserver,
              OnVisit(uri, static_cast<int64_t>(visit->mVisitId),
                      static_cast<PRTime>(visit->mVisitTime * 1000), 0,
                      static_cast<int64_t>(visit->mReferringVisitId),
                      visit->mTransitionType, visit->mPageGuid, visit->mHidden,
                      visit->mVisitCount, visit->mTypedCount))
          break;
        }
        case PlacesEventType::Page_title_changed: {
          const PlacesVisitTitle* title = event->AsPlacesVisitTitle();
          nsCOMPtr<nsIURI> uri;
          if (!title || NS_FAILED(NS_NewURI(getter_AddRefs(uri), title->mUrl))) {
            break;
          }
          ENUMERATE_WEAKARRAY(
              mObservers, nsINavHistoryObserver,
              OnTitleChanged(uri, title->mTitle, title->mPageGuid))
          break;
        }
        case PlacesEventType::Page_removed: {
          const PlacesVisitRemoved* removed = event->AsPlacesVisitRemoved();
          nsCOMPtr<nsIURI> uri;
          if (!removed ||
              NS_FAILED(NS_NewURI(getter_AddRefs(uri), removed->mUrl))) {
            break;
          }
          if (removed->mIsRemovedFromStore) {
            ENUMERATE_WEAKARRAY(
                mObservers, nsINavHistoryObserver,
                OnDeleteURI(uri, removed->mPageGuid, removed->mReason))
          } else {
            // 153 doesn't report the time of the removed visits.
            ENUMERATE_WEAKARRAY(
                mObservers, nsINavHistoryObserver,
                OnDeleteVisits(uri, 0, removed->mPageGuid, removed->mReason,
                               removed->mTransitionType))
          }
          break;
        }
        case PlacesEventType::History_cleared: {
          ENUMERATE_WEAKARRAY(mObservers, nsINavHistoryObserver,
                              OnClearHistory())
          break;
        }
        case PlacesEventType::Pages_rank_changed: {
          ENUMERATE_WEAKARRAY(mObservers, nsINavHistoryObserver,
                              OnManyFrecenciesChanged())
          break;
        }
        case PlacesEventType::Favicon_changed: {
          const PlacesFavicon* favicon = event->AsPlacesFavicon();
          nsCOMPtr<nsIURI> uri;
          if (!favicon ||
              NS_FAILED(NS_NewURI(getter_AddRefs(uri), favicon->mUrl))) {
            break;
          }
          ENUMERATE_WEAKARRAY(
              mObservers, nsINavHistoryObserver,
              OnPageChanged(uri, nsINavHistoryObserver::ATTRIBUTE_FAVICON,
                            favicon->mFaviconUrl, favicon->mPageGuid))
          break;
        }
        default:
          break;
      }
    }
  }

 private:
  HistoryObservers52() = default;
  ~HistoryObservers52() = default;

  static nsTArray<PlacesEventType> Events() {
    return nsTArray<PlacesEventType>{
        PlacesEventType::Page_visited,       PlacesEventType::Page_title_changed,
        PlacesEventType::Page_removed,       PlacesEventType::History_cleared,
        PlacesEventType::Pages_rank_changed, PlacesEventType::Favicon_changed};
  }

  static StaticRefPtr<HistoryObservers52> sInstance;

  nsMaybeWeakPtrArray<nsINavHistoryObserver> mObservers;
  uint32_t mBatchDepth = 0;
  bool mListening = false;
};

StaticRefPtr<HistoryObservers52> HistoryObservers52::sInstance;

nsNavHistoryResultNode* FindNodeByDetails52(
    nsNavHistoryContainerResultNode* aContainer, const nsACString& aURIString,
    PRTime aTime, int64_t aItemId, bool aRecursive) {
  for (int32_t i = 0; i < aContainer->mChildren.Count(); ++i) {
    nsNavHistoryResultNode* child = aContainer->mChildren[i];
    if (child->mURI.Equals(aURIString) && child->mTime == aTime &&
        child->mItemId == aItemId) {
      return child;
    }
    if (aRecursive && child->IsContainer()) {
      nsNavHistoryContainerResultNode* container = child->GetAsContainer();
      if (container->mExpanded) {
        nsNavHistoryResultNode* found = FindNodeByDetails52(
            container, aURIString, aTime, aItemId, aRecursive);
        if (found) {
          return found;
        }
      }
    }
  }
  return nullptr;
}

}  // namespace

nsresult FolderToGuid52(const nsACString& aFolder, nsACString& aGuid) {
  static const struct {
    const char* mName;
    const char* mGuid;
  } kRoots[] = {{"PLACES_ROOT", ROOT_GUID},
                {"BOOKMARKS_MENU", MENU_ROOT_GUID},
                {"TAGS", TAGS_ROOT_GUID},
                {"UNFILED_BOOKMARKS", UNFILED_ROOT_GUID},
                {"TOOLBAR", TOOLBAR_ROOT_GUID},
                {"MOBILE_BOOKMARKS", MOBILE_ROOT_GUID}};
  for (const auto& root : kRoots) {
    if (aFolder.EqualsASCII(root.mName)) {
      aGuid.AssignASCII(root.mGuid);
      return NS_OK;
    }
  }
  nsresult rv;
  int64_t id = PromiseFlatCString(aFolder).ToInteger64(&rv);
  NS_ENSURE_SUCCESS(rv, rv);
  // Item ids resolve through the main thread's connection only; the
  // target_folder_guid() SQL function also parses query strings elsewhere.
  if (!NS_IsMainThread()) {
    return NS_ERROR_NOT_AVAILABLE;
  }
  if (NS_FAILED(FolderIdToGuid(id, aGuid))) {
    aGuid.Truncate();
    aGuid.AppendInt(id);
  }
  return NS_OK;
}

//*****************************************************************************
// nsNavHistoryService52
//*****************************************************************************

nsNavHistoryService52::nsNavHistoryService52(nsNavHistory* aHistory)
    : mHistory(aHistory) {}

nsNavHistoryService52::~nsNavHistoryService52() = default;

NS_IMPL_ADDREF(nsNavHistoryService52)
NS_IMPL_RELEASE(nsNavHistoryService52)

NS_IMETHODIMP
nsNavHistoryService52::QueryInterface(REFNSIID aIID, void** aResult) {
  if (aIID.Equals(NS_GET_IID(nsINavHistoryService52))) {
    nsINavHistoryService52* found = this;
    NS_ADDREF(found);
    *aResult = found;
    return NS_OK;
  }
  return mHistory->QueryInterface(aIID, aResult);
}

NS_IMETHODIMP
nsNavHistoryService52::GetDatabaseStatus(uint16_t* aDatabaseStatus) {
  return mHistory->GetDatabaseStatus(aDatabaseStatus);
}

NS_IMETHODIMP
nsNavHistoryService52::GetHasHistoryEntries(bool* aHasEntries) {
  NS_ENSURE_ARG_POINTER(aHasEntries);
  *aHasEntries = mHistory->hasHistoryEntries();
  return NS_OK;
}

NS_IMETHODIMP
nsNavHistoryService52::GetPageTitle(nsIURI* aURI, nsAString& aTitle) {
  NS_ENSURE_ARG(aURI);
  aTitle.Truncate(0);

  RefPtr<Database> db = Database::GetDatabase();
  NS_ENSURE_STATE(db);
  nsCOMPtr<mozIStorageStatement> stmt = db->GetStatement(
      "SELECT title FROM moz_places "
      "WHERE url_hash = hash(:page_url) AND url = :page_url");
  NS_ENSURE_STATE(stmt);
  mozStorageStatementScoper scoper(stmt);
  nsresult rv = URIBinder::Bind(stmt, "page_url"_ns, aURI);
  NS_ENSURE_SUCCESS(rv, rv);

  bool hasResults = false;
  rv = stmt->ExecuteStep(&hasResults);
  NS_ENSURE_SUCCESS(rv, rv);
  if (!hasResults) {
    aTitle.SetIsVoid(true);
    return NS_OK;
  }
  return stmt->GetString(0, aTitle);
}

NS_IMETHODIMP
nsNavHistoryService52::MarkPageAsFollowedBookmark(nsIURI* aURI) {
  return mHistory->MarkPageAsFollowedBookmark(aURI);
}

NS_IMETHODIMP
nsNavHistoryService52::MarkPageAsTyped(nsIURI* aURI) {
  return mHistory->MarkPageAsTyped(aURI);
}

NS_IMETHODIMP
nsNavHistoryService52::MarkPageAsFollowedLink(nsIURI* aURI) {
  return mHistory->MarkPageAsFollowedLink(aURI);
}

NS_IMETHODIMP
nsNavHistoryService52::CanAddURI(nsIURI* aURI, bool* aCanAdd) {
  return mHistory->CanAddURI(aURI, aCanAdd);
}

NS_IMETHODIMP
nsNavHistoryService52::GetNewQuery(nsINavHistoryQuery52** aQuery) {
  nsCOMPtr<nsINavHistoryQuery> query;
  nsresult rv = mHistory->GetNewQuery(getter_AddRefs(query));
  NS_ENSURE_SUCCESS(rv, rv);
  return Out52(query, aQuery);
}

NS_IMETHODIMP
nsNavHistoryService52::GetNewQueryOptions(
    nsINavHistoryQueryOptions52** aOptions) {
  nsCOMPtr<nsINavHistoryQueryOptions> options;
  nsresult rv = mHistory->GetNewQueryOptions(getter_AddRefs(options));
  NS_ENSURE_SUCCESS(rv, rv);
  return Out52(options, aOptions);
}

NS_IMETHODIMP
nsNavHistoryService52::ExecuteQuery(nsINavHistoryQuery52* aQuery,
                                    nsINavHistoryQueryOptions52* aOptions,
                                    nsINavHistoryResult52** aResult) {
  NS_ENSURE_ARG(aQuery);
  NS_ENSURE_ARG(aOptions);
  nsCOMPtr<nsINavHistoryQuery> query = do_QueryInterface(aQuery);
  nsCOMPtr<nsINavHistoryQueryOptions> options = do_QueryInterface(aOptions);
  NS_ENSURE_ARG(query);
  NS_ENSURE_ARG(options);
  nsCOMPtr<nsINavHistoryResult> result;
  nsresult rv =
      mHistory->ExecuteQuery(query, options, getter_AddRefs(result));
  NS_ENSURE_SUCCESS(rv, rv);
  return Out52(result, aResult);
}

NS_IMETHODIMP
nsNavHistoryService52::ExecuteQueries(nsINavHistoryQuery52** aQueries,
                                      uint32_t aQueryCount,
                                      nsINavHistoryQueryOptions52* aOptions,
                                      nsINavHistoryResult52** aResult) {
  NS_ENSURE_ARG(aOptions);
  if (aQueryCount == 0) {
    nsCOMPtr<nsINavHistoryQuery52> query;
    nsresult rv = GetNewQuery(getter_AddRefs(query));
    NS_ENSURE_SUCCESS(rv, rv);
    return ExecuteQuery(query, aOptions, aResult);
  }
  NS_ENSURE_ARG(aQueries);
  if (aQueryCount > 1) {
    // 153 executes one query; 52 ORed several together.
    return NS_ERROR_NOT_IMPLEMENTED;
  }
  return ExecuteQuery(aQueries[0], aOptions, aResult);
}

NS_IMETHODIMP
nsNavHistoryService52::QueryStringToQueries(
    const nsACString& aQueryString, nsINavHistoryQuery52*** aQueries,
    uint32_t* aResultCount, nsINavHistoryQueryOptions52** aOptions) {
  NS_ENSURE_ARG_POINTER(aQueries);
  NS_ENSURE_ARG_POINTER(aResultCount);
  NS_ENSURE_ARG_POINTER(aOptions);
  *aQueries = nullptr;
  *aResultCount = 0;

  nsTArray<QueryKeyValuePair> tokens;
  nsresult rv = TokenizeQueryString(aQueryString, &tokens);
  NS_ENSURE_SUCCESS(rv, rv);

  // 52 separated ORed queries with an "OR" key; options apply to all of them.
  RefPtr<nsNavHistoryQueryOptions> options = new nsNavHistoryQueryOptions();
  nsTArray<nsTArray<QueryKeyValuePair>> groups;
  if (!tokens.IsEmpty()) {
    groups.AppendElement();
  }
  for (const QueryKeyValuePair& token : tokens) {
    if (token.key.EqualsLiteral("OR")) {
      groups.AppendElement();
    } else {
      groups.LastElement().AppendElement(token);
    }
  }
  nsTArray<QueryKeyValuePair> optionTokens;
  for (const auto& group : groups) {
    optionTokens.AppendElements(group);
  }
  RefPtr<nsNavHistoryQuery> scratch = new nsNavHistoryQuery();
  rv = nsNavHistory::TokensToQuery(optionTokens, scratch, options);
  NS_ENSURE_SUCCESS(rv, rv);

  nsCOMArray<nsINavHistoryQuery52> queries;
  for (const auto& group : groups) {
    RefPtr<nsNavHistoryQuery> query = new nsNavHistoryQuery();
    RefPtr<nsNavHistoryQueryOptions> scratchOptions =
        new nsNavHistoryQueryOptions();
    rv = nsNavHistory::TokensToQuery(group, query, scratchOptions);
    NS_ENSURE_SUCCESS(rv, rv);
    nsCOMPtr<nsINavHistoryQuery52> query52 =
        To52<nsINavHistoryQuery52>(static_cast<nsINavHistoryQuery*>(query));
    queries.AppendElement(query52);
  }

  if (queries.Count() > 0) {
    *aQueries = static_cast<nsINavHistoryQuery52**>(
        moz_xmalloc(sizeof(nsINavHistoryQuery52*) * queries.Count()));
    for (int32_t i = 0; i < queries.Count(); ++i) {
      NS_ADDREF((*aQueries)[i] = queries[i]);
    }
  }
  *aResultCount = queries.Count();
  return Out52(static_cast<nsINavHistoryQueryOptions*>(options), aOptions);
}

NS_IMETHODIMP
nsNavHistoryService52::QueriesToQueryString(
    nsINavHistoryQuery52** aQueries, uint32_t aQueryCount,
    nsINavHistoryQueryOptions52* aOptions, nsACString& aQueryString) {
  NS_ENSURE_ARG(aOptions);
  nsCOMPtr<nsINavHistoryQueryOptions> options = do_QueryInterface(aOptions);
  NS_ENSURE_ARG(options);
  nsCOMPtr<nsINavHistoryQuery> query;
  if (aQueryCount == 0) {
    nsresult rv = mHistory->GetNewQuery(getter_AddRefs(query));
    NS_ENSURE_SUCCESS(rv, rv);
  } else {
    NS_ENSURE_ARG(aQueries);
    if (aQueryCount > 1) {
      // 153 serializes one query; 52 joined several with "OR".
      return NS_ERROR_NOT_IMPLEMENTED;
    }
    query = do_QueryInterface(aQueries[0]);
    NS_ENSURE_ARG(query);
  }
  return mHistory->QueryToQueryString(query, options, aQueryString);
}

NS_IMETHODIMP
nsNavHistoryService52::AddObserver(nsINavHistoryObserver* aObserver,
                                   bool aOwnsWeak) {
  return HistoryObservers52::Get()->Add(aObserver, aOwnsWeak);
}

NS_IMETHODIMP
nsNavHistoryService52::RemoveObserver(nsINavHistoryObserver* aObserver) {
  return HistoryObservers52::Get()->Remove(aObserver);
}

NS_IMETHODIMP
nsNavHistoryService52::GetObservers(uint32_t* aCount,
                                    nsINavHistoryObserver*** aObservers) {
  NS_ENSURE_ARG_POINTER(aCount);
  NS_ENSURE_ARG_POINTER(aObservers);
  *aCount = 0;
  *aObservers = nullptr;

  nsCOMArray<nsINavHistoryObserver> observers;
  HistoryObservers52::Get()->GetObservers(observers);
  if (observers.Count() == 0) {
    return NS_OK;
  }
  *aObservers = static_cast<nsINavHistoryObserver**>(
      moz_xmalloc(sizeof(nsINavHistoryObserver*) * observers.Count()));
  for (int32_t i = 0; i < observers.Count(); ++i) {
    NS_ADDREF((*aObservers)[i] = observers[i]);
  }
  *aCount = observers.Count();
  return NS_OK;
}

NS_IMETHODIMP
nsNavHistoryService52::RunInBatchMode(nsINavHistoryBatchCallback* aCallback,
                                      nsISupports* aUserData) {
  NS_ENSURE_ARG(aCallback);
  RefPtr<HistoryObservers52> observers = HistoryObservers52::Get();
  observers->BeginBatch();
  nsresult rv = aCallback->RunBatched(aUserData);
  observers->EndBatch();
  return rv;
}

NS_IMETHODIMP
nsNavHistoryService52::GetHistoryDisabled(bool* aHistoryDisabled) {
  return mHistory->GetHistoryDisabled(aHistoryDisabled);
}

NS_IMETHODIMP
nsNavHistoryService52::ClearEmbedVisits() {
  // 153 keeps no embed visits.
  return NS_OK;
}

//*****************************************************************************
// nsNavHistoryResultNode52
//*****************************************************************************

nsNavHistoryResultNode52::nsNavHistoryResultNode52(
    nsNavHistoryResultNode* aNode)
    : mNode(aNode) {}

nsNavHistoryResultNode52::~nsNavHistoryResultNode52() = default;

NS_IMPL_ADDREF(nsNavHistoryResultNode52)
NS_IMPL_RELEASE(nsNavHistoryResultNode52)

NS_IMETHODIMP
nsNavHistoryResultNode52::QueryInterface(REFNSIID aIID, void** aResult) {
  nsISupports* found = nullptr;
  if (aIID.Equals(NS_GET_IID(nsINavHistoryResultNode52))) {
    found = static_cast<nsINavHistoryResultNode52*>(this);
  } else if (aIID.Equals(NS_GET_IID(nsINavHistoryContainerResultNode52)) &&
             mNode->IsContainer()) {
    found = static_cast<nsINavHistoryContainerResultNode52*>(this);
  } else if (aIID.Equals(NS_GET_IID(nsINavHistoryQueryResultNode52)) &&
             (mNode->IsQuery() || mNode->IsFolderOrShortcut())) {
    found = static_cast<nsINavHistoryQueryResultNode52*>(this);
  }
  if (found) {
    NS_ADDREF(found);
    *aResult = found;
    return NS_OK;
  }
  return mNode->QueryInterface(aIID, aResult);
}

NS_IMETHODIMP
nsNavHistoryResultNode52::GetParent(
    nsINavHistoryContainerResultNode52** aParent) {
  nsCOMPtr<nsINavHistoryContainerResultNode> parent;
  nsresult rv = mNode->GetParent(getter_AddRefs(parent));
  NS_ENSURE_SUCCESS(rv, rv);
  return Out52(parent, aParent);
}

NS_IMETHODIMP
nsNavHistoryResultNode52::GetParentResult(nsINavHistoryResult52** aResult) {
  nsCOMPtr<nsINavHistoryResult> result;
  nsresult rv = mNode->GetParentResult(getter_AddRefs(result));
  NS_ENSURE_SUCCESS(rv, rv);
  return Out52(result, aResult);
}

NS_IMETHODIMP
nsNavHistoryResultNode52::GetUri(nsACString& aURI) {
  return mNode->GetUri(aURI);
}

NS_IMETHODIMP
nsNavHistoryResultNode52::GetType(uint32_t* aType) {
  return mNode->GetType(aType);
}

NS_IMETHODIMP
nsNavHistoryResultNode52::GetTitle(nsACString& aTitle) {
  return mNode->GetTitle(aTitle);
}

NS_IMETHODIMP
nsNavHistoryResultNode52::GetAccessCount(uint32_t* aAccessCount) {
  return mNode->GetAccessCount(aAccessCount);
}

NS_IMETHODIMP
nsNavHistoryResultNode52::GetTime(PRTime* aTime) {
  return mNode->GetTime(aTime);
}

NS_IMETHODIMP
nsNavHistoryResultNode52::GetIcon(nsACString& aIcon) {
  return mNode->GetIcon(aIcon);
}

NS_IMETHODIMP
nsNavHistoryResultNode52::GetIndentLevel(int32_t* aIndentLevel) {
  return mNode->GetIndentLevel(aIndentLevel);
}

NS_IMETHODIMP
nsNavHistoryResultNode52::GetBookmarkIndex(int32_t* aBookmarkIndex) {
  return mNode->GetBookmarkIndex(aBookmarkIndex);
}

NS_IMETHODIMP
nsNavHistoryResultNode52::GetItemId(int64_t* aItemId) {
  return mNode->GetItemId(aItemId);
}

NS_IMETHODIMP
nsNavHistoryResultNode52::GetDateAdded(PRTime* aDateAdded) {
  return mNode->GetDateAdded(aDateAdded);
}

NS_IMETHODIMP
nsNavHistoryResultNode52::GetLastModified(PRTime* aLastModified) {
  return mNode->GetLastModified(aLastModified);
}

NS_IMETHODIMP
nsNavHistoryResultNode52::GetTags(nsAString& aTags) {
  return mNode->GetTags(aTags);
}

NS_IMETHODIMP
nsNavHistoryResultNode52::GetPageGuid(nsACString& aPageGuid) {
  return mNode->GetPageGuid(aPageGuid);
}

NS_IMETHODIMP
nsNavHistoryResultNode52::GetBookmarkGuid(nsACString& aBookmarkGuid) {
  return mNode->GetBookmarkGuid(aBookmarkGuid);
}

NS_IMETHODIMP
nsNavHistoryResultNode52::GetVisitId(int64_t* aVisitId) {
  return mNode->GetVisitId(aVisitId);
}

NS_IMETHODIMP
nsNavHistoryResultNode52::GetFromVisitId(int64_t* aFromVisitId) {
  NS_ENSURE_ARG_POINTER(aFromVisitId);
  *aFromVisitId = mNode->mFromVisitId;
  return NS_OK;
}

NS_IMETHODIMP
nsNavHistoryResultNode52::GetVisitType(uint32_t* aVisitType) {
  return mNode->GetVisitType(aVisitType);
}

NS_IMETHODIMP
nsNavHistoryResultNode52::GetContainerOpen(bool* aContainerOpen) {
  NS_ENSURE_STATE(mNode->IsContainer());
  return mNode->GetAsContainer()->GetContainerOpen(aContainerOpen);
}

NS_IMETHODIMP
nsNavHistoryResultNode52::SetContainerOpen(bool aContainerOpen) {
  NS_ENSURE_STATE(mNode->IsContainer());
  return mNode->GetAsContainer()->SetContainerOpen(aContainerOpen);
}

NS_IMETHODIMP
nsNavHistoryResultNode52::GetState(uint16_t* aState) {
  NS_ENSURE_STATE(mNode->IsContainer());
  return mNode->GetAsContainer()->GetState(aState);
}

NS_IMETHODIMP
nsNavHistoryResultNode52::GetHasChildren(bool* aHasChildren) {
  NS_ENSURE_STATE(mNode->IsContainer());
  return mNode->GetAsContainer()->GetHasChildren(aHasChildren);
}

NS_IMETHODIMP
nsNavHistoryResultNode52::GetChildCount(uint32_t* aChildCount) {
  NS_ENSURE_STATE(mNode->IsContainer());
  return mNode->GetAsContainer()->GetChildCount(aChildCount);
}

NS_IMETHODIMP
nsNavHistoryResultNode52::GetChild(uint32_t aIndex,
                                   nsINavHistoryResultNode52** aChild) {
  NS_ENSURE_STATE(mNode->IsContainer());
  nsCOMPtr<nsINavHistoryResultNode> child;
  nsresult rv =
      mNode->GetAsContainer()->GetChild(aIndex, getter_AddRefs(child));
  NS_ENSURE_SUCCESS(rv, rv);
  return Out52(child, aChild);
}

NS_IMETHODIMP
nsNavHistoryResultNode52::GetChildIndex(nsINavHistoryResultNode52* aNode,
                                        uint32_t* aIndex) {
  NS_ENSURE_STATE(mNode->IsContainer());
  nsCOMPtr<nsINavHistoryResultNode> node = do_QueryInterface(aNode);
  NS_ENSURE_ARG(node);
  return mNode->GetAsContainer()->GetChildIndex(node, aIndex);
}

NS_IMETHODIMP
nsNavHistoryResultNode52::FindNodeByDetails(
    const nsACString& aURIString, PRTime aTime, int64_t aItemId,
    bool aRecursive, nsINavHistoryResultNode52** aNode) {
  NS_ENSURE_STATE(mNode->IsContainer());
  NS_ENSURE_ARG_POINTER(aNode);
  *aNode = nullptr;
  nsNavHistoryContainerResultNode* container = mNode->GetAsContainer();
  if (!container->mExpanded) {
    return NS_ERROR_NOT_AVAILABLE;
  }
  nsNavHistoryResultNode* found = FindNodeByDetails52(
      container, aURIString, aTime, aItemId, aRecursive);
  if (!found) {
    return NS_OK;
  }
  return Out52(static_cast<nsINavHistoryResultNode*>(found), aNode);
}

NS_IMETHODIMP
nsNavHistoryResultNode52::GetQueries(uint32_t* aQueryCount,
                                     nsINavHistoryQuery52*** aQueries) {
  NS_ENSURE_ARG_POINTER(aQueryCount);
  NS_ENSURE_ARG_POINTER(aQueries);
  *aQueryCount = 0;
  *aQueries = nullptr;
  nsCOMPtr<nsINavHistoryQueryResultNode> node =
      do_QueryInterface(static_cast<nsINavHistoryResultNode*>(mNode));
  NS_ENSURE_STATE(node);
  nsCOMPtr<nsINavHistoryQuery> query;
  nsresult rv = node->GetQuery(getter_AddRefs(query));
  NS_ENSURE_SUCCESS(rv, rv);
  nsCOMPtr<nsINavHistoryQuery52> query52 = To52<nsINavHistoryQuery52>(query);
  if (!query52) {
    return NS_OK;
  }
  *aQueries =
      static_cast<nsINavHistoryQuery52**>(moz_xmalloc(sizeof(nsINavHistoryQuery52*)));
  query52.forget(&(*aQueries)[0]);
  *aQueryCount = 1;
  return NS_OK;
}

NS_IMETHODIMP
nsNavHistoryResultNode52::GetQueryOptions(
    nsINavHistoryQueryOptions52** aOptions) {
  nsCOMPtr<nsINavHistoryQueryResultNode> node =
      do_QueryInterface(static_cast<nsINavHistoryResultNode*>(mNode));
  NS_ENSURE_STATE(node);
  nsCOMPtr<nsINavHistoryQueryOptions> options;
  nsresult rv = node->GetQueryOptions(getter_AddRefs(options));
  NS_ENSURE_SUCCESS(rv, rv);
  return Out52(options, aOptions);
}

NS_IMETHODIMP
nsNavHistoryResultNode52::GetFolderItemId(int64_t* aFolderItemId) {
  nsCOMPtr<nsINavHistoryQueryResultNode> node =
      do_QueryInterface(static_cast<nsINavHistoryResultNode*>(mNode));
  NS_ENSURE_STATE(node);
  return node->GetFolderItemId(aFolderItemId);
}

NS_IMETHODIMP
nsNavHistoryResultNode52::GetTargetFolderGuid(nsACString& aGuid) {
  nsCOMPtr<nsINavHistoryQueryResultNode> node =
      do_QueryInterface(static_cast<nsINavHistoryResultNode*>(mNode));
  NS_ENSURE_STATE(node);
  return node->GetTargetFolderGuid(aGuid);
}

//*****************************************************************************
// nsNavHistoryResultObserver52Wrapper
//*****************************************************************************

nsNavHistoryResultObserver52Wrapper::nsNavHistoryResultObserver52Wrapper(
    nsINavHistoryResultObserver52* aObserver, bool aOwnsWeak) {
  if (aOwnsWeak) {
    mWeakObserver = do_GetWeakReference(aObserver);
  } else {
    mObserver = aObserver;
  }
}

nsNavHistoryResultObserver52Wrapper::~nsNavHistoryResultObserver52Wrapper() =
    default;

NS_IMPL_CYCLE_COLLECTION(nsNavHistoryResultObserver52Wrapper, mObserver)

NS_IMPL_CYCLE_COLLECTING_ADDREF(nsNavHistoryResultObserver52Wrapper)
NS_IMPL_CYCLE_COLLECTING_RELEASE(nsNavHistoryResultObserver52Wrapper)

NS_INTERFACE_MAP_BEGIN_CYCLE_COLLECTION(nsNavHistoryResultObserver52Wrapper)
  NS_INTERFACE_MAP_ENTRY(nsNavHistoryResultObserver52Wrapper)
  NS_INTERFACE_MAP_ENTRY(nsINavHistoryResultObserver)
  NS_INTERFACE_MAP_ENTRY(nsISupports)
NS_INTERFACE_MAP_END

already_AddRefed<nsINavHistoryResultObserver52>
nsNavHistoryResultObserver52Wrapper::Observer() {
  nsCOMPtr<nsINavHistoryResultObserver52> observer = mObserver;
  if (!observer && mWeakObserver) {
    observer = do_QueryReferent(mWeakObserver);
  }
  return observer.forget();
}

#define FORWARD_52(_call)                                       \
  nsCOMPtr<nsINavHistoryResultObserver52> observer = Observer(); \
  if (!observer) {                                              \
    return NS_OK;                                               \
  }                                                             \
  return observer->_call;

NS_IMETHODIMP
nsNavHistoryResultObserver52Wrapper::GetSkipHistoryDetailsNotifications(
    bool* aSkip) {
  *aSkip = false;
  return NS_OK;
}

NS_IMETHODIMP
nsNavHistoryResultObserver52Wrapper::NodeInserted(
    nsINavHistoryContainerResultNode* aParent, nsINavHistoryResultNode* aNode,
    uint32_t aNewIndex) {
  FORWARD_52(NodeInserted(
      To52<nsINavHistoryContainerResultNode52>(aParent).get(),
      To52<nsINavHistoryResultNode52>(aNode).get(), aNewIndex))
}

NS_IMETHODIMP
nsNavHistoryResultObserver52Wrapper::NodeRemoved(
    nsINavHistoryContainerResultNode* aParent, nsINavHistoryResultNode* aItem,
    uint32_t aOldIndex) {
  FORWARD_52(NodeRemoved(
      To52<nsINavHistoryContainerResultNode52>(aParent).get(),
      To52<nsINavHistoryResultNode52>(aItem).get(), aOldIndex))
}

NS_IMETHODIMP
nsNavHistoryResultObserver52Wrapper::NodeMoved(
    nsINavHistoryResultNode* aNode,
    nsINavHistoryContainerResultNode* aOldParent, uint32_t aOldIndex,
    nsINavHistoryContainerResultNode* aNewParent, uint32_t aNewIndex) {
  FORWARD_52(NodeMoved(
      To52<nsINavHistoryResultNode52>(aNode).get(),
      To52<nsINavHistoryContainerResultNode52>(aOldParent).get(), aOldIndex,
      To52<nsINavHistoryContainerResultNode52>(aNewParent).get(), aNewIndex))
}

NS_IMETHODIMP
nsNavHistoryResultObserver52Wrapper::NodeTitleChanged(
    nsINavHistoryResultNode* aNode, const nsACString& aNewTitle) {
  FORWARD_52(NodeTitleChanged(To52<nsINavHistoryResultNode52>(aNode).get(),
                              aNewTitle))
}

NS_IMETHODIMP
nsNavHistoryResultObserver52Wrapper::NodeURIChanged(
    nsINavHistoryResultNode* aNode, const nsACString& aOldURI) {
  // 52 passed the new URI; 153 passes the old one.
  nsAutoCString newURI;
  nsresult rv = aNode->GetUri(newURI);
  NS_ENSURE_SUCCESS(rv, rv);
  FORWARD_52(
      NodeURIChanged(To52<nsINavHistoryResultNode52>(aNode).get(), newURI))
}

NS_IMETHODIMP
nsNavHistoryResultObserver52Wrapper::NodeIconChanged(
    nsINavHistoryResultNode* aNode) {
  FORWARD_52(NodeIconChanged(To52<nsINavHistoryResultNode52>(aNode).get()))
}

NS_IMETHODIMP
nsNavHistoryResultObserver52Wrapper::NodeHistoryDetailsChanged(
    nsINavHistoryResultNode* aNode, PRTime aOldVisitDate,
    uint32_t aOldAccessCount) {
  // 52 passed the new values; 153 passes the old ones.
  PRTime time = 0;
  uint32_t accessCount = 0;
  nsresult rv = aNode->GetTime(&time);
  NS_ENSURE_SUCCESS(rv, rv);
  rv = aNode->GetAccessCount(&accessCount);
  NS_ENSURE_SUCCESS(rv, rv);
  FORWARD_52(NodeHistoryDetailsChanged(
      To52<nsINavHistoryResultNode52>(aNode).get(), time, accessCount))
}

NS_IMETHODIMP
nsNavHistoryResultObserver52Wrapper::NodeTagsChanged(
    nsINavHistoryResultNode* aNode) {
  FORWARD_52(NodeTagsChanged(To52<nsINavHistoryResultNode52>(aNode).get()))
}

NS_IMETHODIMP
nsNavHistoryResultObserver52Wrapper::NodeKeywordChanged(
    nsINavHistoryResultNode* aNode, const nsACString& aNewKeyword) {
  FORWARD_52(NodeKeywordChanged(
      To52<nsINavHistoryResultNode52>(aNode).get(), aNewKeyword))
}

NS_IMETHODIMP
nsNavHistoryResultObserver52Wrapper::NodeDateAddedChanged(
    nsINavHistoryResultNode* aNode, PRTime aNewValue) {
  FORWARD_52(NodeDateAddedChanged(
      To52<nsINavHistoryResultNode52>(aNode).get(), aNewValue))
}

NS_IMETHODIMP
nsNavHistoryResultObserver52Wrapper::NodeLastModifiedChanged(
    nsINavHistoryResultNode* aNode, PRTime aNewValue) {
  FORWARD_52(NodeLastModifiedChanged(
      To52<nsINavHistoryResultNode52>(aNode).get(), aNewValue))
}

NS_IMETHODIMP
nsNavHistoryResultObserver52Wrapper::ContainerStateChanged(
    nsINavHistoryContainerResultNode* aContainerNode, uint32_t aOldState,
    uint32_t aNewState) {
  FORWARD_52(ContainerStateChanged(
      To52<nsINavHistoryContainerResultNode52>(aContainerNode).get(),
      aOldState, aNewState))
}

NS_IMETHODIMP
nsNavHistoryResultObserver52Wrapper::InvalidateContainer(
    nsINavHistoryContainerResultNode* aContainerNode) {
  FORWARD_52(InvalidateContainer(
      To52<nsINavHistoryContainerResultNode52>(aContainerNode).get()))
}

NS_IMETHODIMP
nsNavHistoryResultObserver52Wrapper::SortingChanged(uint16_t aSortingMode) {
  FORWARD_52(SortingChanged(aSortingMode))
}

NS_IMETHODIMP
nsNavHistoryResultObserver52Wrapper::Batching(bool aToggleMode) {
  FORWARD_52(Batching(aToggleMode))
}

NS_IMETHODIMP
nsNavHistoryResultObserver52Wrapper::GetResult(nsINavHistoryResult** aResult) {
  NS_ENSURE_ARG_POINTER(aResult);
  *aResult = nullptr;
  nsCOMPtr<nsINavHistoryResultObserver52> observer = Observer();
  if (!observer) {
    return NS_OK;
  }
  nsCOMPtr<nsINavHistoryResult52> result;
  nsresult rv = observer->GetResult(getter_AddRefs(result));
  NS_ENSURE_SUCCESS(rv, rv);
  nsCOMPtr<nsINavHistoryResult> result153 = do_QueryInterface(result);
  result153.forget(aResult);
  return NS_OK;
}

NS_IMETHODIMP
nsNavHistoryResultObserver52Wrapper::SetResult(nsINavHistoryResult* aResult) {
  FORWARD_52(SetResult(To52<nsINavHistoryResult52>(aResult).get()))
}

#undef FORWARD_52

//*****************************************************************************
// nsNavHistoryResult52
//*****************************************************************************

nsNavHistoryResult52::nsNavHistoryResult52(nsNavHistoryResult* aResult)
    : mResult(aResult) {}

nsNavHistoryResult52::~nsNavHistoryResult52() = default;

NS_IMPL_ADDREF(nsNavHistoryResult52)
NS_IMPL_RELEASE(nsNavHistoryResult52)

NS_IMETHODIMP
nsNavHistoryResult52::QueryInterface(REFNSIID aIID, void** aResult) {
  if (aIID.Equals(NS_GET_IID(nsINavHistoryResult52))) {
    nsINavHistoryResult52* found = this;
    NS_ADDREF(found);
    *aResult = found;
    return NS_OK;
  }
  return mResult->QueryInterface(aIID, aResult);
}

NS_IMETHODIMP
nsNavHistoryResult52::GetSortingMode(uint16_t* aSortingMode) {
  return mResult->GetSortingMode(aSortingMode);
}

NS_IMETHODIMP
nsNavHistoryResult52::SetSortingMode(uint16_t aSortingMode) {
  return mResult->SetSortingMode(aSortingMode);
}

NS_IMETHODIMP
nsNavHistoryResult52::GetSortingAnnotation(nsACString& aSortingAnnotation) {
  aSortingAnnotation = mResult->mOptions->SortingAnnotation();
  return NS_OK;
}

NS_IMETHODIMP
nsNavHistoryResult52::SetSortingAnnotation(
    const nsACString& aSortingAnnotation) {
  mResult->mOptions->SetSortingAnnotation(aSortingAnnotation);
  return NS_OK;
}

NS_IMETHODIMP
nsNavHistoryResult52::GetSuppressNotifications(bool* aSuppress) {
  return mResult->GetSuppressNotifications(aSuppress);
}

NS_IMETHODIMP
nsNavHistoryResult52::SetSuppressNotifications(bool aSuppress) {
  return mResult->SetSuppressNotifications(aSuppress);
}

// The wrapper a 52 observer was registered with, if any. Wrappers whose
// weakly held observer went away are dropped on the way.
static already_AddRefed<nsNavHistoryResultObserver52Wrapper> FindWrapper52(
    nsNavHistoryResult* aResult, nsINavHistoryResultObserver52* aObserver) {
  RefPtr<nsNavHistoryResultObserver52Wrapper> found;
  nsTArray<RefPtr<nsNavHistoryResultObserver52Wrapper>> dead;
  for (uint32_t i = 0; i < aResult->mObservers.Length(); ++i) {
    nsCOMPtr<nsINavHistoryResultObserver> entry =
        aResult->mObservers.ElementAt(i).GetValue();
    RefPtr<nsNavHistoryResultObserver52Wrapper> wrapper =
        do_QueryObject(entry);
    if (!wrapper) {
      continue;
    }
    nsCOMPtr<nsINavHistoryResultObserver52> observer = wrapper->Observer();
    if (!observer) {
      dead.AppendElement(wrapper);
    } else if (!found && SameCOMIdentity(observer, aObserver)) {
      found = wrapper;
    }
  }
  for (const auto& wrapper : dead) {
    aResult->RemoveObserver(wrapper);
  }
  return found.forget();
}

NS_IMETHODIMP
nsNavHistoryResult52::AddObserver(nsINavHistoryResultObserver52* aObserver,
                                  bool aOwnsWeak) {
  NS_ENSURE_ARG(aObserver);
  RefPtr<nsNavHistoryResultObserver52Wrapper> wrapper =
      FindWrapper52(mResult, aObserver);
  if (wrapper) {
    return NS_OK;
  }
  wrapper = new nsNavHistoryResultObserver52Wrapper(aObserver, aOwnsWeak);
  NS_ENSURE_TRUE(wrapper->IsValid(), NS_ERROR_INVALID_ARG);
  return mResult->AddObserver(wrapper, false);
}

NS_IMETHODIMP
nsNavHistoryResult52::RemoveObserver(nsINavHistoryResultObserver52* aObserver) {
  NS_ENSURE_ARG(aObserver);
  RefPtr<nsNavHistoryResultObserver52Wrapper> wrapper =
      FindWrapper52(mResult, aObserver);
  NS_ENSURE_TRUE(wrapper, NS_ERROR_INVALID_ARG);
  return mResult->RemoveObserver(wrapper);
}

NS_IMETHODIMP
nsNavHistoryResult52::GetRoot(nsINavHistoryContainerResultNode52** aRoot) {
  nsCOMPtr<nsINavHistoryContainerResultNode> root;
  nsresult rv = mResult->GetRoot(getter_AddRefs(root));
  NS_ENSURE_SUCCESS(rv, rv);
  return Out52(root, aRoot);
}

//*****************************************************************************
// nsNavHistoryQuery52
//*****************************************************************************

nsNavHistoryQuery52::nsNavHistoryQuery52(nsNavHistoryQuery* aQuery)
    : mQuery(aQuery) {}

nsNavHistoryQuery52::~nsNavHistoryQuery52() = default;

NS_IMPL_ADDREF(nsNavHistoryQuery52)
NS_IMPL_RELEASE(nsNavHistoryQuery52)

NS_IMETHODIMP
nsNavHistoryQuery52::QueryInterface(REFNSIID aIID, void** aResult) {
  if (aIID.Equals(NS_GET_IID(nsINavHistoryQuery52))) {
    nsINavHistoryQuery52* found = this;
    NS_ADDREF(found);
    *aResult = found;
    return NS_OK;
  }
  return mQuery->QueryInterface(aIID, aResult);
}

NS_IMETHODIMP
nsNavHistoryQuery52::GetBeginTime(PRTime* aBeginTime) {
  return mQuery->GetBeginTime(aBeginTime);
}

NS_IMETHODIMP
nsNavHistoryQuery52::SetBeginTime(PRTime aBeginTime) {
  return mQuery->SetBeginTime(aBeginTime);
}

NS_IMETHODIMP
nsNavHistoryQuery52::GetBeginTimeReference(uint32_t* aReference) {
  return mQuery->GetBeginTimeReference(aReference);
}

NS_IMETHODIMP
nsNavHistoryQuery52::SetBeginTimeReference(uint32_t aReference) {
  return mQuery->SetBeginTimeReference(aReference);
}

NS_IMETHODIMP
nsNavHistoryQuery52::GetHasBeginTime(bool* aHasIt) {
  return mQuery->GetHasBeginTime(aHasIt);
}

NS_IMETHODIMP
nsNavHistoryQuery52::GetAbsoluteBeginTime(PRTime* aTime) {
  return mQuery->GetAbsoluteBeginTime(aTime);
}

NS_IMETHODIMP
nsNavHistoryQuery52::GetEndTime(PRTime* aEndTime) {
  return mQuery->GetEndTime(aEndTime);
}

NS_IMETHODIMP
nsNavHistoryQuery52::SetEndTime(PRTime aEndTime) {
  return mQuery->SetEndTime(aEndTime);
}

NS_IMETHODIMP
nsNavHistoryQuery52::GetEndTimeReference(uint32_t* aReference) {
  return mQuery->GetEndTimeReference(aReference);
}

NS_IMETHODIMP
nsNavHistoryQuery52::SetEndTimeReference(uint32_t aReference) {
  return mQuery->SetEndTimeReference(aReference);
}

NS_IMETHODIMP
nsNavHistoryQuery52::GetHasEndTime(bool* aHasIt) {
  return mQuery->GetHasEndTime(aHasIt);
}

NS_IMETHODIMP
nsNavHistoryQuery52::GetAbsoluteEndTime(PRTime* aTime) {
  return mQuery->GetAbsoluteEndTime(aTime);
}

NS_IMETHODIMP
nsNavHistoryQuery52::GetSearchTerms(nsAString& aSearchTerms) {
  return mQuery->GetSearchTerms(aSearchTerms);
}

NS_IMETHODIMP
nsNavHistoryQuery52::SetSearchTerms(const nsAString& aSearchTerms) {
  return mQuery->SetSearchTerms(aSearchTerms);
}

NS_IMETHODIMP
nsNavHistoryQuery52::GetHasSearchTerms(bool* aHasIt) {
  return mQuery->GetHasSearchTerms(aHasIt);
}

NS_IMETHODIMP
nsNavHistoryQuery52::GetMinVisits(int32_t* aVisits) {
  return mQuery->GetMinVisits(aVisits);
}

NS_IMETHODIMP
nsNavHistoryQuery52::SetMinVisits(int32_t aVisits) {
  return mQuery->SetMinVisits(aVisits);
}

NS_IMETHODIMP
nsNavHistoryQuery52::GetMaxVisits(int32_t* aVisits) {
  return mQuery->GetMaxVisits(aVisits);
}

NS_IMETHODIMP
nsNavHistoryQuery52::SetMaxVisits(int32_t aVisits) {
  return mQuery->SetMaxVisits(aVisits);
}

NS_IMETHODIMP
nsNavHistoryQuery52::SetTransitions(const uint32_t* aTransitions,
                                    uint32_t aCount) {
  if (aCount && !aTransitions) {
    return NS_ERROR_INVALID_ARG;
  }
  nsTArray<uint32_t> transitions;
  transitions.AppendElements(aTransitions, aCount);
  return mQuery->SetTransitions(transitions);
}

NS_IMETHODIMP
nsNavHistoryQuery52::GetTransitions(uint32_t* aCount,
                                    uint32_t** aTransitions) {
  NS_ENSURE_ARG_POINTER(aCount);
  NS_ENSURE_ARG_POINTER(aTransitions);
  const nsTArray<uint32_t>& transitions = mQuery->Transitions();
  *aCount = transitions.Length();
  *aTransitions = nullptr;
  if (*aCount) {
    *aTransitions =
        static_cast<uint32_t*>(moz_xmalloc(*aCount * sizeof(uint32_t)));
    memcpy(*aTransitions, transitions.Elements(), *aCount * sizeof(uint32_t));
  }
  return NS_OK;
}

NS_IMETHODIMP
nsNavHistoryQuery52::GetTransitionCount(uint32_t* aCount) {
  return mQuery->GetTransitionCount(aCount);
}

NS_IMETHODIMP
nsNavHistoryQuery52::GetOnlyBookmarked(bool* aOnlyBookmarked) {
  NS_ENSURE_ARG_POINTER(aOnlyBookmarked);
  *aOnlyBookmarked = mQuery->OnlyBookmarked();
  return NS_OK;
}

NS_IMETHODIMP
nsNavHistoryQuery52::SetOnlyBookmarked(bool aOnlyBookmarked) {
  mQuery->SetOnlyBookmarked(aOnlyBookmarked);
  return NS_OK;
}

NS_IMETHODIMP
nsNavHistoryQuery52::GetDomainIsHost(bool* aDomainIsHost) {
  return mQuery->GetDomainIsHost(aDomainIsHost);
}

NS_IMETHODIMP
nsNavHistoryQuery52::SetDomainIsHost(bool aDomainIsHost) {
  return mQuery->SetDomainIsHost(aDomainIsHost);
}

NS_IMETHODIMP
nsNavHistoryQuery52::GetDomain(nsACString& aDomain) {
  return mQuery->GetDomain(aDomain);
}

NS_IMETHODIMP
nsNavHistoryQuery52::SetDomain(const nsACString& aDomain) {
  return mQuery->SetDomain(aDomain);
}

NS_IMETHODIMP
nsNavHistoryQuery52::GetHasDomain(bool* aHasIt) {
  return mQuery->GetHasDomain(aHasIt);
}

NS_IMETHODIMP
nsNavHistoryQuery52::GetUri(nsIURI** aURI) { return mQuery->GetUri(aURI); }

NS_IMETHODIMP
nsNavHistoryQuery52::SetUri(nsIURI* aURI) { return mQuery->SetUri(aURI); }

NS_IMETHODIMP
nsNavHistoryQuery52::GetHasUri(bool* aHasIt) {
  return mQuery->GetHasUri(aHasIt);
}

NS_IMETHODIMP
nsNavHistoryQuery52::GetAnnotationIsNot(bool* aIsNot) {
  NS_ENSURE_ARG_POINTER(aIsNot);
  *aIsNot = mQuery->AnnotationIsNot();
  return NS_OK;
}

NS_IMETHODIMP
nsNavHistoryQuery52::SetAnnotationIsNot(bool aIsNot) {
  mQuery->SetAnnotationIsNot(aIsNot);
  return NS_OK;
}

NS_IMETHODIMP
nsNavHistoryQuery52::GetAnnotation(nsACString& aAnnotation) {
  aAnnotation = mQuery->Annotation();
  return NS_OK;
}

NS_IMETHODIMP
nsNavHistoryQuery52::SetAnnotation(const nsACString& aAnnotation) {
  mQuery->SetAnnotation(aAnnotation);
  return NS_OK;
}

NS_IMETHODIMP
nsNavHistoryQuery52::GetHasAnnotation(bool* aHasIt) {
  NS_ENSURE_ARG_POINTER(aHasIt);
  *aHasIt = !mQuery->Annotation().IsEmpty();
  return NS_OK;
}

NS_IMETHODIMP
nsNavHistoryQuery52::GetTags(nsIVariant** aTags) {
  return mQuery->GetTags(aTags);
}

NS_IMETHODIMP
nsNavHistoryQuery52::SetTags(nsIVariant* aTags) {
  return mQuery->SetTags(aTags);
}

NS_IMETHODIMP
nsNavHistoryQuery52::GetTagsAreNot(bool* aTagsAreNot) {
  return mQuery->GetTagsAreNot(aTagsAreNot);
}

NS_IMETHODIMP
nsNavHistoryQuery52::SetTagsAreNot(bool aTagsAreNot) {
  return mQuery->SetTagsAreNot(aTagsAreNot);
}

NS_IMETHODIMP
nsNavHistoryQuery52::GetFolders(uint32_t* aCount, int64_t** aFolders) {
  NS_ENSURE_ARG_POINTER(aCount);
  NS_ENSURE_ARG_POINTER(aFolders);
  nsTArray<int64_t> ids;
  GuidsToFolderIds(mQuery->Parents(), ids);
  *aCount = ids.Length();
  *aFolders = nullptr;
  if (*aCount) {
    *aFolders = static_cast<int64_t*>(moz_xmalloc(*aCount * sizeof(int64_t)));
    memcpy(*aFolders, ids.Elements(), *aCount * sizeof(int64_t));
  }
  return NS_OK;
}

NS_IMETHODIMP
nsNavHistoryQuery52::GetFolderCount(uint32_t* aCount) {
  return mQuery->GetParentCount(aCount);
}

NS_IMETHODIMP
nsNavHistoryQuery52::SetFolders(const int64_t* aFolders, uint32_t aCount) {
  if (aCount && !aFolders) {
    return NS_ERROR_INVALID_ARG;
  }
  nsTArray<nsCString> guids;
  FolderIdsToGuids(aFolders, aCount, guids);
  return mQuery->SetParents(guids);
}

NS_IMETHODIMP
nsNavHistoryQuery52::Clone(nsINavHistoryQuery52** aClone) {
  nsCOMPtr<nsINavHistoryQuery> clone;
  nsresult rv =
      static_cast<nsINavHistoryQuery*>(mQuery)->Clone(getter_AddRefs(clone));
  NS_ENSURE_SUCCESS(rv, rv);
  return Out52(clone, aClone);
}

//*****************************************************************************
// nsNavHistoryQueryOptions52
//*****************************************************************************

nsNavHistoryQueryOptions52::nsNavHistoryQueryOptions52(
    nsNavHistoryQueryOptions* aOptions)
    : mOptions(aOptions) {}

nsNavHistoryQueryOptions52::~nsNavHistoryQueryOptions52() = default;

NS_IMPL_ADDREF(nsNavHistoryQueryOptions52)
NS_IMPL_RELEASE(nsNavHistoryQueryOptions52)

NS_IMETHODIMP
nsNavHistoryQueryOptions52::QueryInterface(REFNSIID aIID, void** aResult) {
  if (aIID.Equals(NS_GET_IID(nsINavHistoryQueryOptions52))) {
    nsINavHistoryQueryOptions52* found = this;
    NS_ADDREF(found);
    *aResult = found;
    return NS_OK;
  }
  return mOptions->QueryInterface(aIID, aResult);
}

NS_IMETHODIMP
nsNavHistoryQueryOptions52::GetSortingMode(uint16_t* aMode) {
  return mOptions->GetSortingMode(aMode);
}

NS_IMETHODIMP
nsNavHistoryQueryOptions52::SetSortingMode(uint16_t aMode) {
  return mOptions->SetSortingMode(aMode);
}

NS_IMETHODIMP
nsNavHistoryQueryOptions52::GetSortingAnnotation(nsACString& aAnnotation) {
  aAnnotation = mOptions->SortingAnnotation();
  return NS_OK;
}

NS_IMETHODIMP
nsNavHistoryQueryOptions52::SetSortingAnnotation(
    const nsACString& aAnnotation) {
  mOptions->SetSortingAnnotation(aAnnotation);
  return NS_OK;
}

NS_IMETHODIMP
nsNavHistoryQueryOptions52::GetResultType(uint16_t* aType) {
  return mOptions->GetResultType(aType);
}

NS_IMETHODIMP
nsNavHistoryQueryOptions52::SetResultType(uint16_t aType) {
  return mOptions->SetResultType(aType);
}

NS_IMETHODIMP
nsNavHistoryQueryOptions52::GetExcludeItems(bool* aExclude) {
  return mOptions->GetExcludeItems(aExclude);
}

NS_IMETHODIMP
nsNavHistoryQueryOptions52::SetExcludeItems(bool aExclude) {
  return mOptions->SetExcludeItems(aExclude);
}

NS_IMETHODIMP
nsNavHistoryQueryOptions52::GetExcludeQueries(bool* aExclude) {
  return mOptions->GetExcludeQueries(aExclude);
}

NS_IMETHODIMP
nsNavHistoryQueryOptions52::SetExcludeQueries(bool aExclude) {
  return mOptions->SetExcludeQueries(aExclude);
}

NS_IMETHODIMP
nsNavHistoryQueryOptions52::GetExcludeReadOnlyFolders(bool* aExclude) {
  NS_ENSURE_ARG_POINTER(aExclude);
  *aExclude = mOptions->ExcludeReadOnlyFolders();
  return NS_OK;
}

NS_IMETHODIMP
nsNavHistoryQueryOptions52::SetExcludeReadOnlyFolders(bool aExclude) {
  mOptions->SetExcludeReadOnlyFolders(aExclude);
  return NS_OK;
}

NS_IMETHODIMP
nsNavHistoryQueryOptions52::GetExpandQueries(bool* aExpand) {
  return mOptions->GetExpandQueries(aExpand);
}

NS_IMETHODIMP
nsNavHistoryQueryOptions52::SetExpandQueries(bool aExpand) {
  return mOptions->SetExpandQueries(aExpand);
}

NS_IMETHODIMP
nsNavHistoryQueryOptions52::GetIncludeHidden(bool* aIncludeHidden) {
  return mOptions->GetIncludeHidden(aIncludeHidden);
}

NS_IMETHODIMP
nsNavHistoryQueryOptions52::SetIncludeHidden(bool aIncludeHidden) {
  return mOptions->SetIncludeHidden(aIncludeHidden);
}

NS_IMETHODIMP
nsNavHistoryQueryOptions52::GetMaxResults(uint32_t* aMaxResults) {
  return mOptions->GetMaxResults(aMaxResults);
}

NS_IMETHODIMP
nsNavHistoryQueryOptions52::SetMaxResults(uint32_t aMaxResults) {
  return mOptions->SetMaxResults(aMaxResults);
}

NS_IMETHODIMP
nsNavHistoryQueryOptions52::GetQueryType(uint16_t* aQueryType) {
  return mOptions->GetQueryType(aQueryType);
}

NS_IMETHODIMP
nsNavHistoryQueryOptions52::SetQueryType(uint16_t aQueryType) {
  return mOptions->SetQueryType(aQueryType);
}

NS_IMETHODIMP
nsNavHistoryQueryOptions52::GetAsyncEnabled(bool* aAsyncEnabled) {
  return mOptions->GetAsyncEnabled(aAsyncEnabled);
}

NS_IMETHODIMP
nsNavHistoryQueryOptions52::SetAsyncEnabled(bool aAsyncEnabled) {
  return mOptions->SetAsyncEnabled(aAsyncEnabled);
}

NS_IMETHODIMP
nsNavHistoryQueryOptions52::Clone(nsINavHistoryQueryOptions52** aClone) {
  nsCOMPtr<nsINavHistoryQueryOptions> clone;
  nsresult rv = static_cast<nsINavHistoryQueryOptions*>(mOptions)->Clone(
      getter_AddRefs(clone));
  NS_ENSURE_SUCCESS(rv, rv);
  return Out52(clone, aClone);
}
