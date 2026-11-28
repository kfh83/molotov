/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "nsTransactionList.h"

#include "mozilla/TransactionStack.h"
#include "TransactionItem.h"
#include "nsCOMPtr.h"
#include "nsError.h"
#include "nsITransaction.h"
#include "nsITransactionManager.h"

using mozilla::TransactionItem;
using mozilla::TransactionStack;

NS_IMPL_ISUPPORTS(nsTransactionList, nsITransactionList)

nsTransactionList::nsTransactionList(nsITransactionManager* aTxnMgr,
                                     TransactionStack* aTxnStack)
    : mTxnStack(aTxnStack) {
  if (aTxnMgr) {
    mTxnMgr = do_GetWeakReference(aTxnMgr);
  }
}

nsTransactionList::nsTransactionList(nsITransactionManager* aTxnMgr,
                                     TransactionItem* aTxnItem)
    : mTxnStack(nullptr), mTxnItem(aTxnItem) {
  if (aTxnMgr) {
    mTxnMgr = do_GetWeakReference(aTxnMgr);
  }
}

nsTransactionList::~nsTransactionList() = default;

nsresult nsTransactionList::GetItemAt(int32_t aIndex, TransactionItem** aItem) {
  *aItem = nullptr;
  nsCOMPtr<nsITransactionManager> txMgr = do_QueryReferent(mTxnMgr);
  NS_ENSURE_TRUE(txMgr, NS_ERROR_FAILURE);
  if (aIndex < 0) {
    return NS_ERROR_FAILURE;
  }
  RefPtr<TransactionItem> item;
  if (mTxnStack) {
    if (static_cast<size_t>(aIndex) >= mTxnStack->GetSize()) {
      return NS_ERROR_FAILURE;
    }
    item = mTxnStack->GetItemAt(aIndex);
  } else if (mTxnItem) {
    nsresult rv = mTxnItem->GetChild(aIndex, getter_AddRefs(item));
    NS_ENSURE_SUCCESS(rv, rv);
  }
  NS_ENSURE_TRUE(item, NS_ERROR_FAILURE);
  item.forget(aItem);
  return NS_OK;
}

NS_IMETHODIMP nsTransactionList::GetNumItems(int32_t* aNumItems) {
  NS_ENSURE_TRUE(aNumItems, NS_ERROR_NULL_POINTER);
  *aNumItems = 0;
  nsCOMPtr<nsITransactionManager> txMgr = do_QueryReferent(mTxnMgr);
  NS_ENSURE_TRUE(txMgr, NS_ERROR_FAILURE);
  if (mTxnStack) {
    *aNumItems = static_cast<int32_t>(mTxnStack->GetSize());
  } else if (mTxnItem) {
    *aNumItems = static_cast<int32_t>(mTxnItem->NumberOfChildren());
  }
  return NS_OK;
}

NS_IMETHODIMP nsTransactionList::ItemIsBatch(int32_t aIndex, bool* aIsBatch) {
  NS_ENSURE_TRUE(aIsBatch, NS_ERROR_NULL_POINTER);
  *aIsBatch = false;
  RefPtr<TransactionItem> item;
  nsresult rv = GetItemAt(aIndex, getter_AddRefs(item));
  NS_ENSURE_SUCCESS(rv, rv);
  nsCOMPtr<nsITransaction> transaction = item->GetTransaction();
  *aIsBatch = !transaction;
  return NS_OK;
}

NS_IMETHODIMP nsTransactionList::GetData(int32_t aIndex, uint32_t* aLength,
                                         nsISupports*** aData) {
  RefPtr<TransactionItem> item;
  nsresult rv = GetItemAt(aIndex, getter_AddRefs(item));
  NS_ENSURE_SUCCESS(rv, rv);

  nsCOMArray<nsISupports>& data = item->GetData();
  nsISupports** ret = static_cast<nsISupports**>(
      moz_xmalloc(data.Count() * sizeof(nsISupports*)));
  for (int32_t i = 0; i < data.Count(); i++) {
    NS_ADDREF(ret[i] = data[i]);
  }
  *aLength = data.Count();
  *aData = ret;
  return NS_OK;
}

NS_IMETHODIMP nsTransactionList::GetItem(int32_t aIndex,
                                         nsITransaction** aItem) {
  NS_ENSURE_TRUE(aItem, NS_ERROR_NULL_POINTER);
  *aItem = nullptr;
  RefPtr<TransactionItem> item;
  nsresult rv = GetItemAt(aIndex, getter_AddRefs(item));
  NS_ENSURE_SUCCESS(rv, rv);
  *aItem = item->GetTransaction().take();
  return NS_OK;
}

NS_IMETHODIMP nsTransactionList::GetNumChildrenForItem(int32_t aIndex,
                                                       int32_t* aNumChildren) {
  NS_ENSURE_TRUE(aNumChildren, NS_ERROR_NULL_POINTER);
  *aNumChildren = 0;
  RefPtr<TransactionItem> item;
  nsresult rv = GetItemAt(aIndex, getter_AddRefs(item));
  NS_ENSURE_SUCCESS(rv, rv);
  *aNumChildren = static_cast<int32_t>(item->NumberOfChildren());
  return NS_OK;
}

NS_IMETHODIMP nsTransactionList::GetChildListForItem(
    int32_t aIndex, nsITransactionList** aTxnList) {
  NS_ENSURE_TRUE(aTxnList, NS_ERROR_NULL_POINTER);
  *aTxnList = nullptr;
  RefPtr<TransactionItem> item;
  nsresult rv = GetItemAt(aIndex, getter_AddRefs(item));
  NS_ENSURE_SUCCESS(rv, rv);
  nsCOMPtr<nsITransactionManager> txMgr = do_QueryReferent(mTxnMgr);
  RefPtr<nsTransactionList> list = new nsTransactionList(txMgr, item);
  list.forget(aTxnList);
  return NS_OK;
}
