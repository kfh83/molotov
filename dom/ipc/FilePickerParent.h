/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef mozilla_dom_FilePickerParent_h
#define mozilla_dom_FilePickerParent_h

#include "mozilla/dom/BrowsingContext.h"
#include "mozilla/dom/File.h"
#include "mozilla/dom/PFilePickerParent.h"
#include "nsCOMArray.h"
#include "nsIEventTarget.h"
#include "nsIFilePicker.h"
#include "nsThreadUtils.h"

class nsIFile;

namespace mozilla::dom {

class FilePickerParent : public PFilePickerParent {
 public:
  FilePickerParent(const nsString& aTitle, const nsIFilePicker153::Mode& aMode,
                   BrowsingContext* aBrowsingContext)
      : mTitle(aTitle),
        mMode(aMode),
        mBrowsingContext(aBrowsingContext),
        mResult(nsIFilePicker153::returnOK) {}

 private:
  virtual ~FilePickerParent();

 public:
  NS_INLINE_DECL_REFCOUNTING(FilePickerParent, final)

  void Done(nsIFilePicker153::ResultCode aResult);

  struct BlobImplOrString {
    RefPtr<BlobImpl> mBlobImpl;
    nsString mDirectoryPath;

    enum { eBlobImpl, eDirectoryPath } mType;
  };

  void SendFilesOrDirectories(
      const nsTArray<BlobImplOrString>& aData,
      const nsTArray<RefPtr<BlobImpl>>& aFilesInWebKitDirectory);

  mozilla::ipc::IPCResult RecvOpen(
      const int16_t& aSelectedType, const bool& aAddToRecentDocs,
      const nsString& aDefaultFile, const nsString& aDefaultExtension,
      nsTArray<nsString>&& aFilters, nsTArray<nsString>&& aFilterNames,
      nsTArray<nsString>&& aRawFilters, const nsString& aDisplayDirectory,
      const nsString& aDisplaySpecialDirectory, const nsString& aOkButtonLabel,
      const nsIFilePicker153::CaptureTarget& aCapture);

  virtual void ActorDestroy(ActorDestroyReason aWhy) override;

  class FilePickerShownCallback : public nsIFilePickerShownCallback153 {
   public:
    explicit FilePickerShownCallback(FilePickerParent* aFilePickerParent)
        : mFilePickerParent(aFilePickerParent) {}

    NS_DECL_ISUPPORTS
    NS_DECL_NSIFILEPICKERSHOWNCALLBACK153

    void Destroy();

   private:
    virtual ~FilePickerShownCallback() = default;
    RefPtr<FilePickerParent> mFilePickerParent;
  };

 private:
  bool CreateFilePicker();

  // This runnable is used to do some I/O operation on a separate thread.
  class IORunnable : public Runnable {
    RefPtr<FilePickerParent> mFilePickerParent;
    nsTArray<nsCOMPtr<nsIFile>> mFiles;
    nsTArray<BlobImplOrString> mResults;
    nsCOMPtr<nsIEventTarget> mEventTarget;
    nsTArray<RefPtr<BlobImpl>> mFilesInWebKitDirectory;
    bool mIsDirectory;

   public:
    IORunnable(FilePickerParent* aFPParent,
               nsTArray<nsCOMPtr<nsIFile>>&& aFiles,
               nsTArray<RefPtr<BlobImpl>>&& aFilesInWebKitDirectory,
               bool aIsDirectory);

    bool Dispatch();
    NS_IMETHOD Run() override;
    void Destroy();
  };

  RefPtr<IORunnable> mRunnable;
  RefPtr<FilePickerShownCallback> mCallback;
  nsCOMPtr<nsIFilePicker153> mFilePicker;

  nsString mTitle;
  nsIFilePicker153::Mode mMode;
  RefPtr<mozilla::dom::BrowsingContext> mBrowsingContext;
  nsIFilePicker153::ResultCode mResult;
};

}  // namespace mozilla::dom

#endif  // mozilla_dom_FilePickerParent_h
