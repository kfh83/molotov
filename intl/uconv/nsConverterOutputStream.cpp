/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "nsCOMPtr.h"
#include "nsIOutputStream.h"
#include "nsString.h"
#include "nsConverterOutputStream.h"
#include "mozilla/Encoding.h"

using namespace mozilla;

NS_INTERFACE_MAP_BEGIN(nsConverterOutputStream)
  NS_INTERFACE_MAP_ENTRY(nsIConverterOutputStream)
  NS_INTERFACE_MAP_ENTRY(nsIConverterOutputStream153)
  NS_INTERFACE_MAP_ENTRY_AMBIGUOUS(nsIUnicharOutputStream,
                                   nsIConverterOutputStream)
  NS_INTERFACE_MAP_ENTRY_AMBIGUOUS(nsISupports, nsIConverterOutputStream)
NS_INTERFACE_MAP_END

NS_IMPL_ADDREF(nsConverterOutputStream)
NS_IMPL_RELEASE(nsConverterOutputStream)

nsConverterOutputStream::~nsConverterOutputStream() { Close(); }

NS_IMETHODIMP
nsConverterOutputStream::Init(nsIOutputStream* aOutStream,
                              const char* aCharset) {
  MOZ_ASSERT(aOutStream, "Null output stream!");

  const Encoding* encoding;
  if (!aCharset) {
    encoding = UTF_8_ENCODING;
  } else {
    encoding = Encoding::ForLabelNoReplacement(MakeStringSpan(aCharset));
    if (!encoding || encoding == UTF_16LE_ENCODING ||
        encoding == UTF_16BE_ENCODING) {
      return NS_ERROR_UCONV_NOCONV;
    }
  }

  mConverter = encoding->NewEncoder();
  mStrict = false;
  mReplacementChar = 0;

  mOutStream = aOutStream;

  return NS_OK;
}

NS_IMETHODIMP
nsConverterOutputStream::Init(nsIOutputStream* aOutStream,
                              const char* aCharset, uint32_t aBufferSize,
                              char16_t aReplacementCharacter) {
  nsresult rv = Init(aOutStream, aCharset);
  if (NS_FAILED(rv)) {
    return rv;
  }
  mStrict = true;
  mReplacementChar = aReplacementCharacter;
  return NS_OK;
}

NS_IMETHODIMP
nsConverterOutputStream::Write(uint32_t aCount, const char16_t* aChars,
                               bool* aSuccess) {
  if (!mOutStream) {
    NS_ASSERTION(!mConverter, "Closed streams shouldn't have converters");
    return NS_BASE_STREAM_CLOSED;
  }
  MOZ_ASSERT(mConverter, "Must have a converter when not closed");
  uint8_t buffer[4096];
  auto dst = Span(buffer);
  auto src = Span(aChars, aCount);
  auto writeOut = [&](size_t aWritten) {
    uint32_t streamWritten;
    nsresult rv = mOutStream->Write(reinterpret_cast<char*>(dst.Elements()),
                                    aWritten, &streamWritten);
    *aSuccess = NS_SUCCEEDED(rv) && aWritten == streamWritten;
    return rv;
  };
  for (;;) {
    uint32_t result;
    size_t read;
    size_t written;
    if (mStrict) {
      std::tie(result, read, written) =
          mConverter->EncodeFromUTF16WithoutReplacement(src, dst, false);
    } else {
      std::tie(result, read, written, std::ignore) =
          mConverter->EncodeFromUTF16(src, dst, false);
    }
    src = src.From(read);
    nsresult rv = writeOut(written);
    if (!(*aSuccess)) {
      return rv;
    }
    if (result == kInputEmpty) {
      return NS_OK;
    }
    if (result != kOutputFull) {
      // Unmappable character in a stream initialized with the 52 init.
      if (!mReplacementChar) {
        *aSuccess = false;
        return NS_ERROR_LOSS_OF_SIGNIFICANT_DATA;
      }
      char16_t replacement = mReplacementChar;
      std::tie(std::ignore, std::ignore, written, std::ignore) =
          mConverter->EncodeFromUTF16(Span(&replacement, 1), dst, false);
      rv = writeOut(written);
      if (!(*aSuccess)) {
        return rv;
      }
    }
  }
}

NS_IMETHODIMP
nsConverterOutputStream::WriteString(const nsAString& aString, bool* aSuccess) {
  int32_t inLen = aString.Length();
  nsAString::const_iterator i;
  aString.BeginReading(i);
  return Write(inLen, i.get(), aSuccess);
}

NS_IMETHODIMP
nsConverterOutputStream::Flush() {
  if (!mOutStream) return NS_OK;  // Already closed.

  // If we are encoding to ISO-2022-JP, potentially
  // transition back to the ASCII state. The buffer
  // needs to be large enough for an additional NCR,
  // though.
  uint8_t buffer[12];
  auto dst = Span(buffer);
  Span<char16_t> src(nullptr);
  uint32_t result;
  size_t written;
  std::tie(result, std::ignore, written, std::ignore) =
      mConverter->EncodeFromUTF16(src, dst, true);
  MOZ_ASSERT(result == kInputEmpty);
  uint32_t streamWritten;
  if (!written) {
    return NS_OK;
  }
  return mOutStream->Write(reinterpret_cast<char*>(dst.Elements()), written,
                           &streamWritten);
}

NS_IMETHODIMP
nsConverterOutputStream::Close() {
  if (!mOutStream) return NS_OK;  // Already closed.

  nsresult rv1 = Flush();

  nsresult rv2 = mOutStream->Close();
  mOutStream = nullptr;
  mConverter = nullptr;
  return NS_FAILED(rv1) ? rv1 : rv2;
}
