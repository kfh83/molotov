/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef nsNavBookmarks_h_
#define nsNavBookmarks_h_

#include "nsINavBookmarksService.h"
#include "nsITransaction.h"
#include "INativePlacesEventCallback.h"
#include "nsNavHistory.h"
#include "nsToolkitCompsCID.h"
#include "nsCategoryCache.h"
#include "nsMaybeWeakPtr.h"
#include "nsTHashtable.h"
#include "mozilla/Attributes.h"
#include "prtime.h"

class nsNavBookmarks;

namespace mozilla {
namespace places {

enum BookmarkStatementId {
  DB_FIND_REDIRECTED_BOOKMARK = 0,
  DB_GET_BOOKMARKS_FOR_URI
};

struct BookmarkData {
  int64_t id = -1;
  nsCString url;
  nsCString title;
  int32_t position = -1;
  int64_t placeId = -1;
  int64_t parentId = -1;
  int64_t grandParentId = -1;
  int32_t type = 0;
  int32_t syncStatus = nsINavBookmarksService153::SYNC_STATUS_UNKNOWN;
  nsCString serviceCID;
  PRTime dateAdded = 0;
  PRTime lastModified = 0;
  nsCString guid;
  nsCString parentGuid;
};

struct ItemVisitData {
  BookmarkData bookmark;
  int64_t visitId;
  uint32_t transitionType;
  PRTime time;
};

struct TombstoneData {
  nsCString guid;
  PRTime dateRemoved;
};

typedef void (nsNavBookmarks::*ItemVisitMethod)(const ItemVisitData&);

enum BookmarkDate { DATE_ADDED = 0, LAST_MODIFIED };

}  // namespace places
}  // namespace mozilla

class nsNavBookmarks final
    : public nsINavBookmarksService,
      public nsINavBookmarksService153,
      public nsIObserver,
      public nsSupportsWeakReference,
      public mozilla::places::INativePlacesEventCallback {
 public:
  NS_DECL_ISUPPORTS
  NS_DECL_NSINAVBOOKMARKSSERVICE153
  NS_DECL_NSIOBSERVER

  // nsINavBookmarksService members nsINavBookmarksService153 lacks.
  NS_IMETHOD GetPlacesRoot(int64_t* aPlacesRoot) override;
  NS_IMETHOD GetBookmarksMenuFolder(int64_t* aBookmarksMenuFolder) override;
  NS_IMETHOD GetUnfiledBookmarksFolder(
      int64_t* aUnfiledBookmarksFolder) override;
  NS_IMETHOD GetToolbarFolder(int64_t* aToolbarFolder) override;
  NS_IMETHOD GetMobileFolder(int64_t* aMobileFolder) override;
  NS_IMETHOD GetRemoveFolderTransaction(int64_t aItemId, uint16_t aSource,
                                        nsITransaction** _retval) override;
  MOZ_CAN_RUN_SCRIPT_BOUNDARY
  NS_IMETHOD RemoveFolderChildren(int64_t aItemId, uint16_t aSource) override;
  MOZ_CAN_RUN_SCRIPT_BOUNDARY
  NS_IMETHOD MoveItem(int64_t aItemId, int64_t aNewParentId, int32_t aIndex,
                      uint16_t aSource) override;
  MOZ_CAN_RUN_SCRIPT_BOUNDARY
  NS_IMETHOD InsertSeparator(int64_t aParentId, int32_t aIndex,
                             const nsACString& aGuid, uint16_t aSource,
                             int64_t* _retval) override;
  NS_IMETHOD GetIdForItemAt(int64_t aParentId, int32_t aIndex,
                            int64_t* _retval) override;
  MOZ_CAN_RUN_SCRIPT_BOUNDARY
  NS_IMETHOD SetItemDateAdded(int64_t aItemId, PRTime aDateAdded,
                              uint16_t aSource) override;
  NS_IMETHOD GetItemDateAdded(int64_t aItemId, PRTime* _retval) override;
  NS_IMETHOD GetItemLastModified(int64_t aItemId, PRTime* _retval) override;
  NS_IMETHOD GetBookmarkURI(int64_t aItemId, nsIURI** _retval) override;
  NS_IMETHOD GetItemIndex(int64_t aItemId, int32_t* _retval) override;
  MOZ_CAN_RUN_SCRIPT_BOUNDARY
  NS_IMETHOD SetItemIndex(int64_t aItemId, int32_t aNewIndex,
                          uint16_t aSource) override;
  NS_IMETHOD GetItemType(int64_t aItemId, uint16_t* _retval) override;
  NS_IMETHOD IsBookmarked(nsIURI* aURI, bool* _retval) override;
  NS_IMETHOD GetBookmarkedURIFor(nsIURI* aURI, nsIURI** _retval) override;
  MOZ_CAN_RUN_SCRIPT_BOUNDARY
  NS_IMETHOD ChangeBookmarkURI(int64_t aItemId, nsIURI* aNewURI,
                               uint16_t aSource) override;
  NS_IMETHOD GetFolderIdForItem(int64_t aItemId, int64_t* _retval) override;
  NS_IMETHOD GetBookmarkIdsForURI(nsIURI* aURI, uint32_t* count,
                                  int64_t** bookmarks) override;
  MOZ_CAN_RUN_SCRIPT_BOUNDARY
  NS_IMETHOD SetKeywordForBookmark(int64_t aItemId, const nsAString& aKeyword,
                                   uint16_t aSource) override;
  NS_IMETHOD GetKeywordForBookmark(int64_t aItemId,
                                   nsAString& _retval) override;
  NS_IMETHOD GetURIForKeyword(const nsAString& keyword,
                              nsIURI** _retval) override;
  NS_IMETHOD AddObserver(nsINavBookmarkObserver* observer,
                         bool ownsWeak) override;
  NS_IMETHOD RemoveObserver(nsINavBookmarkObserver* observer) override;
  NS_IMETHOD GetObservers(uint32_t* count,
                          nsINavBookmarkObserver*** observers) override;
  NS_IMETHOD RunInBatchMode(nsINavHistoryBatchCallback* aCallback,
                            nsISupports* aUserData) override;

  // INativePlacesEventCallback, notifies nsINavBookmarkObserver observers.
  void HandlePlacesEvent(const PlacesEventSequence& aEvents) override;

  nsNavBookmarks();

  /**
   * Obtains the service's object.
   */
  static already_AddRefed<nsNavBookmarks> GetSingleton();

  /**
   * Initializes the service's object.  This should only be called once.
   */
  nsresult Init();

  static nsNavBookmarks* GetBookmarksService() {
    if (!gBookmarksService) {
      nsCOMPtr<nsINavBookmarksService> serv =
          do_GetService(NS_NAVBOOKMARKSSERVICE_CONTRACTID);
      NS_ENSURE_TRUE(serv, nullptr);
      NS_ASSERTION(gBookmarksService,
                   "Should have static instance pointer now");
    }
    return gBookmarksService;
  }

  typedef mozilla::places::BookmarkData BookmarkData;
  typedef mozilla::places::ItemVisitData ItemVisitData;
  typedef mozilla::places::BookmarkStatementId BookmarkStatementId;

  nsresult OnVisit(nsIURI* aURI, int64_t aVisitId, PRTime aTime,
                   int64_t aSessionId, int64_t aReferringId,
                   uint32_t aTransitionType, const nsACString& aGUID,
                   bool aHidden, uint32_t aVisitCount, uint32_t aTyped,
                   const nsAString& aLastKnownTitle);

  /**
   * Fetches information about the specified id from the database.
   *
   * @param aItemId
   *        Id of the item to fetch information for.
   * @param aBookmark
   *        BookmarkData to store the information.
   */
  nsresult FetchItemInfo(int64_t aItemId, BookmarkData& _bookmark);

  /**
   * Notifies that a bookmark has been visited.
   *
   * @param aItemId
   *        The visited item id.
   * @param aData
   *        Details about the new visit.
   */
  void NotifyItemVisited(const ItemVisitData& aData);

  static const int32_t kGetChildrenIndex_Guid;
  static const int32_t kGetChildrenIndex_Position;
  static const int32_t kGetChildrenIndex_Type;
  static const int32_t kGetChildrenIndex_PlaceID;
  static const int32_t kGetChildrenIndex_SyncStatus;

  static mozilla::Atomic<int64_t> sLastInsertedItemId;
  static void StoreLastInsertedId(const nsACString& aTable,
                                  const int64_t aLastInsertedId);

  static mozilla::Atomic<int64_t> sTotalSyncChanges;
  static void NoteSyncChange();

 private:
  class RemoveFolderTransaction final : public nsITransaction {
   public:
    RemoveFolderTransaction(int64_t aID, uint16_t aSource)
        : mID(aID), mSource(aSource), mParent(0), mIndex(0) {}

    NS_DECL_ISUPPORTS
    MOZ_CAN_RUN_SCRIPT_BOUNDARY NS_IMETHOD DoTransaction() override;
    MOZ_CAN_RUN_SCRIPT_BOUNDARY NS_IMETHOD UndoTransaction() override;
    MOZ_CAN_RUN_SCRIPT_BOUNDARY NS_IMETHOD RedoTransaction() override;
    NS_IMETHOD GetIsTransient(bool* aIsTransient) override;
    NS_IMETHOD Merge(nsITransaction* aTransaction, bool* _retval) override;

   private:
    ~RemoveFolderTransaction() = default;

    int64_t mID;
    uint16_t mSource;
    int64_t mParent;
    nsCString mTitle;
    int32_t mIndex;
  };

  nsresult GetItemIdForGuid(const nsACString& aGuid, int64_t* aItemId);

  nsresult GetLastChildId(int64_t aFolderId, int64_t* aItemId);

  MOZ_CAN_RUN_SCRIPT
  nsresult CreateContainerWithID(int64_t aItemId, int64_t aParent,
                                 const nsACString& aTitle, int32_t aIndex,
                                 const nsACString& aGUID, uint16_t aSource,
                                 int64_t* aNewFolder);

  MOZ_CAN_RUN_SCRIPT
  nsresult NotifyItemMoved(const BookmarkData& aBookmark, int64_t aNewParentId,
                           const nsACString& aNewParentGuid, int32_t aNewIndex,
                           uint16_t aSource);

  void NotifyBookmarksOfPageChanged(
      const nsCOMArray<nsINavBookmarkObserver>& aObservers,
      const nsAString& aPageUrl, const nsACString& aProperty,
      const nsACString& aNewValue);

  void GetObserversArray(nsCOMArray<nsINavBookmarkObserver>& aObservers);

  static nsNavBookmarks* gBookmarksService;

  ~nsNavBookmarks();

  nsresult AdjustIndices(int64_t aFolder, int32_t aStartIndex,
                         int32_t aEndIndex, int32_t aDelta);

  nsresult AdjustSeparatorsSyncCounter(int64_t aFolderId, int32_t aStartIndex,
                                       int64_t aSyncChangeDelta);

  /**
   * Fetches properties of a folder.
   *
   * @param aFolderId
   *        Folder to count children for.
   * @param _folderCount
   *        Number of children in the folder.
   * @param _guid
   *        Unique id of the folder.
   * @param _parentId
   *        Id of the parent of the folder.
   *
   * @throws If folder does not exist.
   */
  nsresult FetchFolderInfo(int64_t aFolderId, int32_t* _folderCount,
                           nsACString& _guid, int64_t* _parentId);

  nsresult AddSyncChangesForBookmarksWithURL(const nsACString& aURL,
                                             int64_t aSyncChangeDelta);

  // Bumps the change counter for all bookmarks with |aURI|. This is used to
  // update tagged bookmarks when adding or changing a tag entry.
  nsresult AddSyncChangesForBookmarksWithURI(nsIURI* aURI,
                                             int64_t aSyncChangeDelta);

  // Bumps the change counter for all bookmarked URLs within |aFolderId|. This
  // is used to update tagged bookmarks when changing or removing a tag folder.
  nsresult AddSyncChangesForBookmarksInFolder(int64_t aFolderId,
                                              int64_t aSyncChangeDelta);

  // Inserts a tombstone for a removed synced item.
  nsresult InsertTombstone(const BookmarkData& aBookmark);

  // Inserts tombstones for removed synced items.
  nsresult InsertTombstones(
      const nsTArray<mozilla::places::TombstoneData>& aTombstones);

  // Removes a stale synced bookmark tombstone.
  nsresult RemoveTombstone(const nsACString& aGUID);

  nsresult SetItemTitleInternal(BookmarkData& aBookmark,
                                const nsACString& aTitle,
                                int64_t aSyncChangeDelta);

  /**
   * This is an handle to the Places database.
   */
  RefPtr<mozilla::places::Database> mDB;

  nsresult SetItemDateInternal(enum mozilla::places::BookmarkDate aDateType,
                               int64_t aSyncChangeDelta, int64_t aItemId,
                               PRTime aValue);

  // Recursive method to build an array of folder's children
  nsresult GetDescendantChildren(int64_t aFolderId,
                                 const nsACString& aFolderGuid,
                                 int64_t aGrandParentId,
                                 nsTArray<BookmarkData>& aFolderChildrenArray);

  enum ItemType {
    BOOKMARK = nsINavBookmarksService153::TYPE_BOOKMARK,
    FOLDER = nsINavBookmarksService153::TYPE_FOLDER,
    SEPARATOR = nsINavBookmarksService153::TYPE_SEPARATOR,
  };

  /**
   * Helper to insert a bookmark in the database.
   *
   *  @param aItemId
   *         The itemId to insert, pass -1 to generate a new one.
   *  @param aPlaceId
   *         The placeId to which this bookmark refers to, pass nullptr for
   *         items that don't refer to an URI (eg. folders, separators, ...).
   *  @param aItemType
   *         The type of the new bookmark, see TYPE_* constants.
   *  @param aParentId
   *         The itemId of the parent folder.
   *  @param aIndex
   *         The position inside the parent folder.
   *  @param aTitle
   *         The title for the new bookmark.
   *         Pass a void string to set a NULL title.
   *  @param aDateAdded
   *         The date for the insertion.
   *  @param [optional] aLastModified
   *         The last modified date for the insertion.
   *         It defaults to aDateAdded.
   *
   *  @return The new item id that has been inserted.
   *
   *  @note This will also update last modified date of the parent folder.
   */
  nsresult InsertBookmarkInDB(int64_t aPlaceId, enum ItemType aItemType,
                              int64_t aParentId, int32_t aIndex,
                              const nsACString& aTitle, PRTime aDateAdded,
                              PRTime aLastModified,
                              const nsACString& aParentGuid,
                              int64_t aGrandParentId, nsIURI* aURI,
                              uint16_t aSource, int64_t* _itemId,
                              nsACString& _guid);

  nsresult GetBookmarksForURI(nsIURI* aURI, nsTArray<BookmarkData>& _bookmarks);

  // Used to enable and disable the observer notifications.
  bool mCanNotify;

  nsMaybeWeakPtrArray<nsINavBookmarkObserver> mObservers;
  nsCategoryCache<nsINavBookmarkObserver> mCacheObservers;
};

#endif  // nsNavBookmarks_h_
