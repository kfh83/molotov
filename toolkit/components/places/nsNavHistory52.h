/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef nsNavHistory52_h_
#define nsNavHistory52_h_

// Firefox 52's history interfaces (nsINavHistoryService, nsINavHistoryResult,
// the result nodes, nsINavHistoryQuery and nsINavHistoryQueryOptions) for the
// objects that implement the later declarations. Each class here is a
// tear-off: the object's QueryInterface creates it for the 52 IID, it holds
// the object strongly, implements the 52 members in terms of the 153 ones, and
// forwards every other QueryInterface to the object, so COM identity stays the
// object's.

#include "mozilla/RefPtr.h"
#include "nsCOMPtr.h"
#include "nsCycleCollectionParticipant.h"
#include "nsINavHistoryService.h"
#include "nsIWeakReferenceUtils.h"
#include "nsString.h"

// QueryInterface map entry handing out a 52 tear-off.
#define NS_INTERFACE_MAP_ENTRY_TEAROFF52(_interface, _allocator) \
  if (aIID.Equals(NS_GET_IID(_interface))) {                     \
    foundInterface = static_cast<_interface*>(_allocator);       \
  } else

class nsNavHistory;
class nsNavHistoryQuery;
class nsNavHistoryQueryOptions;
class nsNavHistoryResult;
class nsNavHistoryResultNode;

// 52 nsINavHistoryService of the history service.
class nsNavHistoryService52 final : public nsINavHistoryService52 {
 public:
  explicit nsNavHistoryService52(nsNavHistory* aHistory);

  NS_DECL_ISUPPORTS
  NS_DECL_NSINAVHISTORYSERVICE52

 private:
  ~nsNavHistoryService52();

  RefPtr<nsNavHistory> mHistory;
};

// 52 nsINavHistoryResultNode, nsINavHistoryContainerResultNode and
// nsINavHistoryQueryResultNode of a result node; the container and query
// interfaces are answered only for nodes that are containers or queries.
class nsNavHistoryResultNode52 final : public nsINavHistoryQueryResultNode52 {
 public:
  explicit nsNavHistoryResultNode52(nsNavHistoryResultNode* aNode);

  NS_DECL_ISUPPORTS
  NS_DECL_NSINAVHISTORYRESULTNODE52
  NS_DECL_NSINAVHISTORYCONTAINERRESULTNODE52
  NS_DECL_NSINAVHISTORYQUERYRESULTNODE52

 private:
  ~nsNavHistoryResultNode52();

  RefPtr<nsNavHistoryResultNode> mNode;
};

// 52 nsINavHistoryResult of a result.
class nsNavHistoryResult52 final : public nsINavHistoryResult52 {
 public:
  explicit nsNavHistoryResult52(nsNavHistoryResult* aResult);

  NS_DECL_ISUPPORTS
  NS_DECL_NSINAVHISTORYRESULT52

 private:
  ~nsNavHistoryResult52();

  RefPtr<nsNavHistoryResult> mResult;
};

// 52 nsINavHistoryQuery of a query.
class nsNavHistoryQuery52 final : public nsINavHistoryQuery52 {
 public:
  explicit nsNavHistoryQuery52(nsNavHistoryQuery* aQuery);

  NS_DECL_ISUPPORTS
  NS_DECL_NSINAVHISTORYQUERY52

 private:
  ~nsNavHistoryQuery52();

  RefPtr<nsNavHistoryQuery> mQuery;
};

// 52 nsINavHistoryQueryOptions of query options.
class nsNavHistoryQueryOptions52 final : public nsINavHistoryQueryOptions52 {
 public:
  explicit nsNavHistoryQueryOptions52(nsNavHistoryQueryOptions* aOptions);

  NS_DECL_ISUPPORTS
  NS_DECL_NSINAVHISTORYQUERYOPTIONS52

 private:
  ~nsNavHistoryQueryOptions52();

  RefPtr<nsNavHistoryQueryOptions> mOptions;
};

#define NS_NAVHISTORYRESULTOBSERVER52WRAPPER_IID \
  {0x3d84a876, 0xea0a, 0x4dd8, {0x95, 0xa7, 0x9d, 0x2c, 0x6f, 0xac, 0x58, 0x64}}

// A 52 nsINavHistoryResultObserver registered on a result: the result calls
// the later declaration, this passes each notification on in 52's form.
class nsNavHistoryResultObserver52Wrapper final
    : public nsINavHistoryResultObserver {
 public:
  nsNavHistoryResultObserver52Wrapper(nsINavHistoryResultObserver52* aObserver,
                                      bool aOwnsWeak);

  NS_INLINE_DECL_STATIC_IID(NS_NAVHISTORYRESULTOBSERVER52WRAPPER_IID)
  NS_DECL_CYCLE_COLLECTING_ISUPPORTS
  NS_DECL_CYCLE_COLLECTION_CLASS(nsNavHistoryResultObserver52Wrapper)
  NS_DECL_NSINAVHISTORYRESULTOBSERVER

  bool IsValid() const { return mObserver || mWeakObserver; }
  already_AddRefed<nsINavHistoryResultObserver52> Observer();

 private:
  ~nsNavHistoryResultObserver52Wrapper();

  nsCOMPtr<nsINavHistoryResultObserver52> mObserver;
  nsWeakPtr mWeakObserver;
};

// Converts a 52 "folder=" query value (an item id, or one of 52's root names
// such as BOOKMARKS_MENU) to the folder's GUID.
nsresult FolderToGuid52(const nsACString& aFolder, nsACString& aGuid);

#endif  // nsNavHistory52_h_
