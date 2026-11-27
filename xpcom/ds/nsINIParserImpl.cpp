/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "nsINIParserImpl.h"

#include "nsCOMPtr.h"
#include "nsIFile.h"
#include "nsINIParser.h"
#include "nsString.h"
#include "nsStringEnumerator.h"
#include "nsTArray.h"

class nsINIParserImpl final : public nsIINIParser,
                              public nsIINIParser153,
                              public nsIINIParserWriter,
                              public nsIINIParserWriter153 {
  ~nsINIParserImpl() = default;

 public:
  NS_DECL_ISUPPORTS
  NS_DECL_NSIINIPARSER153
  NS_DECL_NSIINIPARSERWRITER153

  // nsIINIParserWriter (52)
  NS_IMETHOD WriteFile(nsIFile* aINIFile, uint32_t aFlags) override;

  nsresult Init(nsIFile* aINIFile, bool* aContainedErrors) {
    mINIFile = aINIFile;
    return mParser.Init(aINIFile, aContainedErrors);
  }

 private:
  nsINIParser mParser;
  nsCOMPtr<nsIFile> mINIFile;
  bool ContainsNull(const nsACString& aStr);
};

NS_IMPL_ISUPPORTS(nsINIParserFactory, nsIINIParserFactory,
                  nsIINIParserFactory153)

NS_IMETHODIMP
nsINIParserFactory::CreateINIParser(nsIFile* aINIFile, bool* aContainedErrors,
                                    nsIINIParser153** aResult) {
  *aResult = nullptr;

  RefPtr<nsINIParserImpl> p(new nsINIParserImpl());

  if (aINIFile) {
    nsresult rv = p->Init(aINIFile, aContainedErrors);
    if (NS_FAILED(rv)) {
      return rv;
    }
  }

  p.forget(aResult);
  return NS_OK;
}

NS_IMETHODIMP
nsINIParserFactory::CreateINIParser(nsIFile* aINIFile,
                                    nsIINIParser** aResult) {
  nsCOMPtr<nsIINIParser153> parser;
  nsresult rv = CreateINIParser(aINIFile, nullptr, getter_AddRefs(parser));
  if (NS_FAILED(rv)) {
    *aResult = nullptr;
    return rv;
  }
  return CallQueryInterface(parser, aResult);
}

NS_IMPL_ISUPPORTS(nsINIParserImpl, nsIINIParser, nsIINIParser153,
                  nsIINIParserWriter, nsIINIParserWriter153)

bool nsINIParserImpl::ContainsNull(const nsACString& aStr) {
  return aStr.CountChar('\0') > 0;
}

NS_IMETHODIMP
nsINIParserImpl::GetSections(nsIUTF8StringEnumerator** aResult) {
  nsTArray<nsCString>* strings = new nsTArray<nsCString>;

  nsresult rv = mParser.GetSections([&strings](const char* aSection) {
    strings->AppendElement()->Assign(aSection);
    return true;
  });

  if (NS_SUCCEEDED(rv)) {
    rv = NS_NewAdoptingUTF8StringEnumerator(aResult, strings);
  }

  if (NS_FAILED(rv)) {
    delete strings;
  }

  return rv;
}

NS_IMETHODIMP
nsINIParserImpl::GetKeys(const nsACString& aSection,
                         nsIUTF8StringEnumerator** aResult) {
  if (ContainsNull(aSection)) {
    return NS_ERROR_INVALID_ARG;
  }

  nsTArray<nsCString>* strings = new nsTArray<nsCString>;

  nsresult rv =
      mParser.GetStrings(PromiseFlatCString(aSection).get(),
                         [&strings](const char* aKey, const char* aValue) {
                           strings->AppendElement()->Assign(aKey);
                           return true;
                         });

  if (NS_SUCCEEDED(rv)) {
    rv = NS_NewAdoptingUTF8StringEnumerator(aResult, strings);
  }

  if (NS_FAILED(rv)) {
    delete strings;
  }

  return rv;
}

NS_IMETHODIMP
nsINIParserImpl::GetString(const nsACString& aSection, const nsACString& aKey,
                           nsACString& aResult) {
  if (ContainsNull(aSection) || ContainsNull(aKey)) {
    return NS_ERROR_INVALID_ARG;
  }

  return mParser.GetString(PromiseFlatCString(aSection).get(),
                           PromiseFlatCString(aKey).get(), aResult);
}

NS_IMETHODIMP
nsINIParserImpl::InitFromString(const nsACString& aData,
                                bool* aContainedErrors) {
  return mParser.InitFromString(nsCString(aData), aContainedErrors);
}

NS_IMETHODIMP
nsINIParserImpl::DeleteString(const nsACString& aSection,
                              const nsACString& aKey) {
  if (ContainsNull(aSection) || ContainsNull(aKey)) {
    return NS_ERROR_INVALID_ARG;
  }

  return mParser.DeleteString(PromiseFlatCString(aSection).get(),
                              PromiseFlatCString(aKey).get());
}

NS_IMETHODIMP
nsINIParserImpl::SetString(const nsACString& aSection, const nsACString& aKey,
                           const nsACString& aValue) {
  if (ContainsNull(aSection) || ContainsNull(aKey) || ContainsNull(aValue)) {
    return NS_ERROR_INVALID_ARG;
  }

  return mParser.SetString(PromiseFlatCString(aSection).get(),
                           PromiseFlatCString(aKey).get(),
                           PromiseFlatCString(aValue).get());
}

NS_IMETHODIMP
nsINIParserImpl::WriteFile(nsIFile* aINIFile) {
  return mParser.WriteToFile(aINIFile);
}

NS_IMETHODIMP
nsINIParserImpl::WriteFile(nsIFile* aINIFile, uint32_t aFlags) {
  nsIFile* file = aINIFile ? aINIFile : mINIFile.get();
  NS_ENSURE_ARG(file);

#ifdef XP_WIN
  if (aFlags == nsIINIParserWriter::WRITE_UTF16) {
    nsAutoCString utf8;
    mParser.WriteToString(utf8);
    NS_ConvertUTF8toUTF16 utf16(utf8);

    FILE* fd;
    nsresult rv = file->OpenANSIFileDesc("wb", &fd);
    NS_ENSURE_SUCCESS(rv, rv);

    const char16_t bom = 0xFEFF;
    bool ok = fwrite(&bom, sizeof(bom), 1, fd) == 1 &&
              fwrite(utf16.get(), sizeof(char16_t), utf16.Length(), fd) ==
                  utf16.Length();
    fclose(fd);
    return ok ? NS_OK : NS_ERROR_UNEXPECTED;
  }
#endif

  return mParser.WriteToFile(file);
}

NS_IMETHODIMP
nsINIParserImpl::WriteToString(nsACString& aOutput) {
  aOutput.Truncate();
  mParser.WriteToString(aOutput);

  return NS_OK;
}
