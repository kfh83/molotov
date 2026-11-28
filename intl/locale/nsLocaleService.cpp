/* -*- Mode: C++; tab-width: 2; indent-tabs-mode: nil; c-basic-offset: 2 -*- */
/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "nsLocaleService.h"

#include <ctype.h>
#include <string.h>

#include "mozilla/RefPtr.h"
#include "mozilla/UniquePtr.h"
#include "mozilla/intl/OSPreferences.h"
#include "nsCRT.h"
#include "nsLocale.h"
#include "nsString.h"
#include "nsTArray.h"
#include "plstr.h"
#include "prprf.h"

#if defined(XP_UNIX) && !defined(XP_MACOSX)
#  include <locale.h>
#  define USE_POSIX_PLATFORM_CATEGORIES
#endif

using mozilla::intl::OSPreferences;

static const int kLocaleListLength = 6;
static const char* const kLocaleList[kLocaleListLength] = {
    NSILOCALE_COLLATE, NSILOCALE_CTYPE, NSILOCALE_MONETARY,
    NSILOCALE_NUMERIC, NSILOCALE_TIME,  NSILOCALE_MESSAGE};

#ifdef USE_POSIX_PLATFORM_CATEGORIES
static const int kPosixLocaleCategory[kLocaleListLength] = {
    LC_COLLATE, LC_CTYPE, LC_MONETARY, LC_NUMERIC, LC_TIME,
#  ifdef LC_MESSAGES
    LC_MESSAGES
#  else
    LC_CTYPE
#  endif
};
#endif

#define NSILOCALE_MAX_ACCEPT_LANGUAGE 16
#define NSILOCALE_MAX_ACCEPT_LENGTH 18

static already_AddRefed<nsLocale> MakeLocale(const nsAString& aLocale) {
  RefPtr<nsLocale> locale = new nsLocale();
  for (int i = 0; i < kLocaleListLength; i++) {
    NS_ConvertASCIItoUTF16 category(kLocaleList[i]);
    locale->AddCategory(category, aLocale);
#ifdef USE_POSIX_PLATFORM_CATEGORIES
    category.AppendLiteral("##PLATFORM");
    locale->AddCategory(category, aLocale);
#endif
  }
  return locale.forget();
}

nsLocaleService::nsLocaleService() {
  OSPreferences* osPrefs = OSPreferences::GetInstance();
  if (!osPrefs) {
    return;
  }

  nsAutoCString systemLocale;
  osPrefs->GetSystemLocale(systemLocale);
  if (systemLocale.IsEmpty()) {
    systemLocale.AssignLiteral("en-US");
  }
  RefPtr<nsLocale> system = MakeLocale(NS_ConvertASCIItoUTF16(systemLocale));
#ifdef USE_POSIX_PLATFORM_CATEGORIES
  for (int i = 0; i < kLocaleListLength; i++) {
    const char* platform = setlocale(kPosixLocaleCategory[i], nullptr);
    if (platform && strcmp(platform, "C") != 0 &&
        strcmp(platform, "POSIX") != 0) {
      NS_ConvertASCIItoUTF16 category(kLocaleList[i]);
      category.AppendLiteral("##PLATFORM");
      system->AddCategory(category, NS_ConvertASCIItoUTF16(platform));
    }
  }
#endif
  mSystemLocale = system.forget();

  AutoTArray<nsCString, 10> regionalLocales;
  osPrefs->GetRegionalPrefsLocales(regionalLocales);
  if (regionalLocales.IsEmpty() || regionalLocales[0].Equals(systemLocale)) {
    mApplicationLocale = mSystemLocale;
  } else {
    mApplicationLocale = MakeLocale(NS_ConvertASCIItoUTF16(regionalLocales[0]));
  }
}

NS_IMPL_ISUPPORTS(nsLocaleService, nsILocaleService)

NS_IMETHODIMP
nsLocaleService::NewLocale(const nsAString& aLocale, nsILocale** _retval) {
  *_retval = MakeLocale(aLocale).take();
  return NS_OK;
}

NS_IMETHODIMP
nsLocaleService::GetSystemLocale(nsILocale** _retval) {
  if (mSystemLocale) {
    NS_ADDREF(*_retval = mSystemLocale);
    return NS_OK;
  }

  *_retval = nullptr;
  return NS_ERROR_FAILURE;
}

NS_IMETHODIMP
nsLocaleService::GetApplicationLocale(nsILocale** _retval) {
  if (mApplicationLocale) {
    NS_ADDREF(*_retval = mApplicationLocale);
    return NS_OK;
  }

  *_retval = nullptr;
  return NS_ERROR_FAILURE;
}

NS_IMETHODIMP
nsLocaleService::GetLocaleFromAcceptLanguage(const char* acceptLanguage,
                                             nsILocale** _retval) {
  NS_ENSURE_ARG_POINTER(acceptLanguage);

  char* cPtr;
  char* cPtr1;
  char* cPtr2;
  int i;
  int j;
  int countLang = 0;
  char acceptLanguageList[NSILOCALE_MAX_ACCEPT_LANGUAGE]
                         [NSILOCALE_MAX_ACCEPT_LENGTH];

  auto input = mozilla::MakeUnique<char[]>(strlen(acceptLanguage) + 1);

  strcpy(input.get(), acceptLanguage);
  cPtr1 = input.get() - 1;
  cPtr2 = input.get();

  /* put in standard form */
  while (*(++cPtr1)) {
    if (isalpha(*cPtr1))
      *cPtr2++ = tolower(*cPtr1); /* force lower case */
    else if (isspace(*cPtr1))
      ; /* ignore any space */
    else if (*cPtr1 == '-')
      *cPtr2++ = '_'; /* "-" -> "_"       */
    else if (*cPtr1 == '*')
      ; /* ignore "*"       */
    else
      *cPtr2++ = *cPtr1; /* else unchanged   */
  }
  *cPtr2 = '\0';

  countLang = 0;

  if (strchr(input.get(), ';')) {
    /* deal with the quality values */

    float qvalue[NSILOCALE_MAX_ACCEPT_LANGUAGE];
    float qSwap;
    float bias = 0.0f;
    char* ptrLanguage[NSILOCALE_MAX_ACCEPT_LANGUAGE];
    char* ptrSwap;

    cPtr = nsCRT::strtok(input.get(), ",", &cPtr2);
    while (cPtr) {
      qvalue[countLang] = 1.0f;
      /* add extra parens to get rid of warning */
      if ((cPtr1 = strchr(cPtr, ';')) != nullptr) {
        PR_sscanf(cPtr1, ";q=%f", &qvalue[countLang]);
        *cPtr1 = '\0';
      }
      if (strlen(cPtr) <
          NSILOCALE_MAX_ACCEPT_LANGUAGE) { /* ignore if too long */
        qvalue[countLang] -= (bias += 0.0001f); /* to insure original order */
        ptrLanguage[countLang++] = cPtr;
        if (countLang >= NSILOCALE_MAX_ACCEPT_LANGUAGE)
          break; /* quit if too many */
      }
      cPtr = nsCRT::strtok(cPtr2, ",", &cPtr2);
    }

    /* sort according to decending qvalue */
    /* not a very good algorithm, but count is not likely large */
    for (i = 0; i < countLang - 1; i++) {
      for (j = i + 1; j < countLang; j++) {
        if (qvalue[i] < qvalue[j]) {
          qSwap = qvalue[i];
          qvalue[i] = qvalue[j];
          qvalue[j] = qSwap;
          ptrSwap = ptrLanguage[i];
          ptrLanguage[i] = ptrLanguage[j];
          ptrLanguage[j] = ptrSwap;
        }
      }
    }
    for (i = 0; i < countLang; i++) {
      PL_strncpyz(acceptLanguageList[i], ptrLanguage[i],
                  NSILOCALE_MAX_ACCEPT_LENGTH);
    }

  } else {
    /* simple case: no quality values */

    cPtr = nsCRT::strtok(input.get(), ",", &cPtr2);
    while (cPtr) {
      if (strlen(cPtr) <
          NSILOCALE_MAX_ACCEPT_LENGTH) { /* ignore if too long */
        PL_strncpyz(acceptLanguageList[countLang++], cPtr,
                    NSILOCALE_MAX_ACCEPT_LENGTH);
        if (countLang >= NSILOCALE_MAX_ACCEPT_LANGUAGE)
          break; /* quit if too many */
      }
      cPtr = nsCRT::strtok(cPtr2, ",", &cPtr2);
    }
  }

  //
  // now create the locale
  //
  if (countLang > 0) {
    return NewLocale(NS_ConvertASCIItoUTF16(acceptLanguageList[0]), _retval);
  }

  *_retval = nullptr;
  return NS_ERROR_FAILURE;
}

NS_IMETHODIMP
nsLocaleService::GetLocaleComponentForUserAgent(nsAString& retval) {
  nsCOMPtr<nsILocale> systemLocale;
  nsresult rv = GetSystemLocale(getter_AddRefs(systemLocale));
  if (NS_FAILED(rv)) {
    return rv;
  }
  return systemLocale->GetCategory(NS_ConvertASCIItoUTF16(NSILOCALE_MESSAGE),
                                   retval);
}

nsresult NS_NewLocaleService(nsILocaleService** result) {
  NS_ENSURE_ARG_POINTER(result);
  NS_ADDREF(*result = new nsLocaleService());
  return NS_OK;
}
