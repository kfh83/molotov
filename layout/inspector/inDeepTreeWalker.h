/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef _inDeepTreeWalker_h_
#define _inDeepTreeWalker_h_

#include "inIDeepTreeWalker.h"
#include "nsCOMPtr.h"
#include "nsINode.h"
#include "nsTArray.h"

class nsIDOMNode;
class nsIDOMNodeFilter;

class inDeepTreeWalker final : public inIDeepTreeWalker,
                               public inIDeepTreeWalker153 {
 public:
  NS_DECL_ISUPPORTS
  NS_DECL_INIDEEPTREEWALKER153

  // The inIDeepTreeWalker members that inIDeepTreeWalker153 lacks or types
  // differently.
  NS_IMETHOD Init(nsIDOMNode* aRoot, uint32_t aWhatToShow) override;
  NS_IMETHOD GetRoot(nsIDOMNode** aRoot) override;
  NS_IMETHOD GetWhatToShow(uint32_t* aWhatToShow) override;
  NS_IMETHOD GetFilter(nsIDOMNodeFilter** aFilter) override;
  NS_IMETHOD GetCurrentNode(nsIDOMNode** aCurrentNode) override;
  NS_IMETHOD SetCurrentNode(nsIDOMNode* aCurrentNode) override;
  NS_IMETHOD ParentNode(nsIDOMNode** aResult) override;
  NS_IMETHOD FirstChild(nsIDOMNode** aResult) override;
  NS_IMETHOD LastChild(nsIDOMNode** aResult) override;
  NS_IMETHOD PreviousSibling(nsIDOMNode** aResult) override;
  NS_IMETHOD NextSibling(nsIDOMNode** aResult) override;
  NS_IMETHOD PreviousNode(nsIDOMNode** aResult) override;
  NS_IMETHOD NextNode(nsIDOMNode** aResult) override;

  inDeepTreeWalker();

  using ChildList = AutoTArray<RefPtr<nsINode>, 8>;
  void GetChildren(nsINode& aParent, ChildList&);

 protected:
  virtual ~inDeepTreeWalker();

  already_AddRefed<nsINode> GetParent();
  nsresult EdgeChild(nsINode** _retval, bool aReverse);

  bool mShowAnonymousContent = false;
  bool mShowSubDocuments = false;
  bool mShowDocumentsAsNodes = false;
  uint32_t mWhatToShow = 0xFFFFFFFF;  // NodeFilter.SHOW_ALL

  // The root node. previousNode and parentNode will return
  // null from here.
  nsCOMPtr<nsINode> mRoot;
  nsCOMPtr<nsINode> mCurrentNode;

  // We cache the siblings of mCurrentNode as a list of nodes.
  // Notes: normally siblings are all the children of the parent
  // of mCurrentNode (that are interesting for use for the walk)
  // and mCurrentIndex is the index of mCurrentNode in that list
  ChildList mSiblings;

  // Index of mCurrentNode in the mSiblings list.
  int32_t mCurrentIndex = -1;
};

// {BFCB82C2-5611-4318-90D6-BAF4A7864252}
#define IN_DEEPTREEWALKER_CID \
  {0xbfcb82c2, 0x5611, 0x4318, {0x90, 0xd6, 0xba, 0xf4, 0xa7, 0x86, 0x42, 0x52}}

#endif  // _inDeepTreeWalker_h_
