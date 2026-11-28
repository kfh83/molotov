/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef nsTransactionList_h__
#define nsTransactionList_h__

#include "nsISupportsImpl.h"
#include "nsITransactionList.h"
#include "nsIWeakReferenceUtils.h"

class nsITransactionManager;

namespace mozilla {
class TransactionItem;
class TransactionStack;
}  // namespace mozilla

/** implementation of a transaction list object.
 *
 */
class nsTransactionList final : public nsITransactionList {
 public:
  nsTransactionList(nsITransactionManager* aTxnMgr,
                    mozilla::TransactionStack* aTxnStack);
  nsTransactionList(nsITransactionManager* aTxnMgr,
                    mozilla::TransactionItem* aTxnItem);

  NS_DECL_ISUPPORTS
  NS_DECL_NSITRANSACTIONLIST

 private:
  ~nsTransactionList();

  nsresult GetItemAt(int32_t aIndex, mozilla::TransactionItem** aItem);

  nsWeakPtr mTxnMgr;
  mozilla::TransactionStack* mTxnStack;
  RefPtr<mozilla::TransactionItem> mTxnItem;
};

#endif  // nsTransactionList_h__
