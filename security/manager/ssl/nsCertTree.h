/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef NS_CERTTREE_H_
#define NS_CERTTREE_H_

#include "nsCOMPtr.h"
#include "nsICertTree.h"
#include "nsITreeSelection.h"
#include "nsIX509CertList.h"
#include "TreeViewAdapters.h"
#include "nsIMutableArray.h"
#include "nsNSSComponent.h"
#include "nsTArray.h"
#include "PLDHashTable.h"

/* Disable the "base class XXX should be explicitly initialized
   in the copy constructor" warning. */
#if defined(__clang__)
#  pragma clang diagnostic push
#  pragma clang diagnostic ignored "-Wextra"
#elif defined(__GNUC__)
#  pragma GCC diagnostic push
#  pragma GCC diagnostic ignored "-Wextra"
#endif  // __clang__ || __GNUC__

#include "mozilla/dom/XULTreeElement.h"

#if defined(__clang__)
#  pragma clang diagnostic pop
#elif defined(__GNUC__)
#  pragma GCC diagnostic pop
#endif  // __clang__ || __GNUC__

typedef struct treeArrayElStr treeArrayEl;

struct CompareCacheEntry {
  enum { max_criterions = 3 };
  CompareCacheEntry();

  bool mCritInit[max_criterions];
  nsString mCrit[max_criterions];
};

class nsCertTreeDispInfo : public nsICertTreeItem52, public nsICertTreeItem {
 protected:
  virtual ~nsCertTreeDispInfo();

 public:
  explicit nsCertTreeDispInfo(nsIX509Cert* aCert) : mCert(aCert) {}

  NS_DECL_ISUPPORTS
  NS_DECL_NSICERTTREEITEM
  NS_IMETHOD GetCert(nsIX509Cert52** aCert) override;
  NS_IMETHOD GetHostPort(nsAString& aHostPort) override;

  nsCOMPtr<nsIX509Cert> mCert;
};

class nsCertTree final : public nsICertTree52, public nsICertTree {
 public:
  NS_DECL_ISUPPORTS
  NS_DECL_NSICERTTREE
  NS_DECL_NSITREEVIEW153
  NS_DECL_NSITREEVIEW52_ADAPTERS

  // 52 members of nsITreeView and nsICertTree.
  NS_IMETHOD GetSelection(nsITreeSelection** aSelection) override;
  NS_IMETHOD SetSelection(nsITreeSelection* aSelection) override;
  NS_IMETHOD GetProgressMode(int32_t row, nsITreeColumn* col,
                             int32_t* _retval) override;
  NS_IMETHOD IsSelectable(int32_t row, nsITreeColumn* col,
                          bool* _retval) override;
  NS_IMETHOD PerformAction(const char16_t* action) override;
  NS_IMETHOD PerformActionOnRow(const char16_t* action, int32_t row) override;
  NS_IMETHOD PerformActionOnCell(const char16_t* action, int32_t row,
                                 nsITreeColumn* col) override;
  NS_IMETHOD LoadCerts(uint32_t aType) override;
  NS_IMETHOD LoadCertsFromCache(nsIX509CertList* aCache,
                                uint32_t aType) override;
  NS_IMETHOD GetCert(uint32_t aIndex, nsIX509Cert52** _cert) override;
  NS_IMETHOD GetTreeItem(uint32_t aIndex,
                         nsICertTreeItem52** _treeitem) override;

  nsCertTree();

  enum sortCriterion {
    sort_IssuerOrg,
    sort_Org,
    sort_Token,
    sort_CommonName,
    sort_IssuedDateDescending,
    sort_Email,
    sort_None
  };

 private:
  ~nsCertTree();

  void ClearCompareHash();
  void RemoveCacheEntry(nsIX509Cert* key);

  using CompareCache =
      nsTHashMap<nsIX509Cert*, std::unique_ptr<CompareCacheEntry>>;

  using nsCertCompareFunc = int (*)(CompareCache*, nsIX509Cert* a,
                                    nsIX509Cert* b);

  static CompareCacheEntry* getCacheEntry(CompareCache* cache,
                                          nsIX509Cert* aCert);
  static void CmpInitCriterion(nsIX509Cert* cert, CompareCacheEntry* entry,
                               sortCriterion crit, int32_t level);
  static int32_t CmpByCrit(nsIX509Cert* a, CompareCacheEntry* ace,
                           nsIX509Cert* b, CompareCacheEntry* bce,
                           sortCriterion crit, int32_t level);
  static int32_t CmpBy(CompareCache* cache, nsIX509Cert* a, nsIX509Cert* b,
                       sortCriterion c0, sortCriterion c1, sortCriterion c2);
  static int32_t CmpCACert(CompareCache* cache, nsIX509Cert* a, nsIX509Cert* b);
  static int32_t CmpUserCert(CompareCache* cache, nsIX509Cert* a,
                             nsIX509Cert* b);
  static int32_t CmpEmailCert(CompareCache* cache, nsIX509Cert* a,
                              nsIX509Cert* b);
  nsCertCompareFunc GetCompareFuncFromCertType(uint32_t aType);
  int32_t CountOrganizations();

  static const uint32_t kInitialCacheLength = 64;

  nsTArray<RefPtr<nsCertTreeDispInfo>> mDispInfo;
  RefPtr<mozilla::dom::XULTreeElement> mTree;
  nsCOMPtr<nsITreeSelection153> mSelection;
  treeArrayEl* mTreeArray;
  int32_t mNumOrgs;
  int32_t mNumRows;
  CompareCache mCompareCache;

  treeArrayEl* GetThreadDescAtIndex(int32_t _index);
  already_AddRefed<nsIX509Cert> GetCertAtIndex(
      int32_t _index, int32_t* outAbsoluteCertOffset = nullptr);
  already_AddRefed<nsCertTreeDispInfo> GetDispInfoAtIndex(
      int32_t index, int32_t* outAbsoluteCertOffset = nullptr);
  void FreeCertArray();
  nsresult UpdateUIContents();

  nsresult GetCertsByTypeFromCertList(
      const nsTArray<RefPtr<nsIX509Cert>>& aCertList, uint32_t aWantedType,
      nsCertCompareFunc aCertCmpFn, CompareCache* aCertCmpFnArg);

  nsCOMPtr<nsIMutableArray> mCellText;
};

#endif /* NS_CERTTREE_H_ */
