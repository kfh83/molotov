/* -*- Mode: C++; tab-width: 2; indent-tabs-mode: nil; c-basic-offset: 2 -*- */
/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "nsScriptableDateFormat.h"

#include <string.h>
#include <time.h>

#include "mozilla/Sprintf.h"
#include "mozilla/intl/DateTimeFormat.h"
#include "mozilla/intl/DateTimePatternGenerator.h"
#include "mozilla/intl/FormatBuffer.h"
#include "mozilla/intl/LocaleService.h"
#include "mozilla/intl/OSPreferences.h"
#include "mozIOSPreferences.h"
#include "nsString.h"
#include "nsTArray.h"
#include "prtime.h"

using mozilla::Some;
using mozilla::intl::DateTimeFormat;
using mozilla::intl::DateTimePatternGenerator;
using mozilla::intl::LocaleService;
using mozilla::intl::OSPreferences;

NS_IMPL_ISUPPORTS(nsScriptableDateFormat, nsIScriptableDateFormat)

static bool UsesOSPattern(int32_t aDateFormat, int32_t aTimeFormat) {
  return (aDateFormat == kDateFormatNone || aDateFormat == kDateFormatLong ||
          aDateFormat == kDateFormatShort) &&
         (aTimeFormat == kTimeFormatNone ||
          aTimeFormat == kTimeFormatSeconds ||
          aTimeFormat == kTimeFormatNoSeconds);
}

static nsresult CreateFormat(const nsCString& aLocale, int32_t aDateFormat,
                             int32_t aTimeFormat,
                             mozilla::UniquePtr<DateTimeFormat>& aFormat) {
  if (UsesOSPattern(aDateFormat, aTimeFormat)) {
    int32_t dateStyle = mozIOSPreferences::dateTimeFormatStyleNone;
    if (aDateFormat == kDateFormatLong) {
      dateStyle = mozIOSPreferences::dateTimeFormatStyleLong;
    } else if (aDateFormat == kDateFormatShort) {
      dateStyle = mozIOSPreferences::dateTimeFormatStyleShort;
    }
    int32_t timeStyle = mozIOSPreferences::dateTimeFormatStyleNone;
    if (aTimeFormat == kTimeFormatSeconds) {
      timeStyle = mozIOSPreferences::dateTimeFormatStyleMedium;
    } else if (aTimeFormat == kTimeFormatNoSeconds) {
      timeStyle = mozIOSPreferences::dateTimeFormatStyleShort;
    }

    OSPreferences* osPrefs = OSPreferences::GetInstance();
    NS_ENSURE_TRUE(osPrefs, NS_ERROR_FAILURE);
    nsAutoCString pattern;
    nsresult rv =
        osPrefs->GetDateTimePattern(dateStyle, timeStyle, aLocale, pattern);
    NS_ENSURE_SUCCESS(rv, rv);
    NS_ConvertUTF8toUTF16 pattern16(pattern);
    auto result = DateTimeFormat::TryCreateFromPattern(aLocale, pattern16);
    NS_ENSURE_TRUE(result.isOk(), NS_ERROR_FAILURE);
    aFormat = result.unwrap();
    return NS_OK;
  }

  DateTimeFormat::ComponentsBag bag;
  switch (aDateFormat) {
    case kDateFormatLong:
      bag.weekday = Some(DateTimeFormat::Text::Long);
      bag.year = Some(DateTimeFormat::Numeric::Numeric);
      bag.month = Some(DateTimeFormat::Month::Long);
      bag.day = Some(DateTimeFormat::Numeric::Numeric);
      break;
    case kDateFormatShort:
      bag.year = Some(DateTimeFormat::Numeric::Numeric);
      bag.month = Some(DateTimeFormat::Month::Numeric);
      bag.day = Some(DateTimeFormat::Numeric::Numeric);
      break;
    case kDateFormatYearMonth:
      bag.year = Some(DateTimeFormat::Numeric::Numeric);
      bag.month = Some(DateTimeFormat::Month::TwoDigit);
      break;
    case kDateFormatWeekday:
      bag.weekday = Some(DateTimeFormat::Text::Short);
      break;
    default:
      break;
  }
  switch (aTimeFormat) {
    case kTimeFormatSeconds:
    case kTimeFormatSecondsForce24Hour:
      bag.second = Some(DateTimeFormat::Numeric::TwoDigit);
      [[fallthrough]];
    case kTimeFormatNoSeconds:
    case kTimeFormatNoSecondsForce24Hour:
      bag.hour = Some(DateTimeFormat::Numeric::Numeric);
      bag.minute = Some(DateTimeFormat::Numeric::TwoDigit);
      break;
    default:
      break;
  }
  if (aTimeFormat == kTimeFormatSecondsForce24Hour ||
      aTimeFormat == kTimeFormatNoSecondsForce24Hour) {
    bag.hour = Some(DateTimeFormat::Numeric::TwoDigit);
    bag.hourCycle = Some(DateTimeFormat::HourCycle::H23);
  }

  auto generator = DateTimePatternGenerator::TryCreate(aLocale.get());
  NS_ENSURE_TRUE(generator.isOk(), NS_ERROR_FAILURE);
  auto patternGenerator = generator.unwrap();
  auto result = DateTimeFormat::TryCreateFromComponents(
      aLocale, bag, patternGenerator.get());
  NS_ENSURE_TRUE(result.isOk(), NS_ERROR_FAILURE);
  aFormat = result.unwrap();
  return NS_OK;
}

NS_IMETHODIMP
nsScriptableDateFormat::FormatDateTime(
    const char16_t* aLocale, int32_t dateFormatSelector,
    int32_t timeFormatSelector, int32_t year, int32_t month, int32_t day,
    int32_t hour, int32_t minute, int32_t second, char16_t** dateTimeString) {
  NS_ENSURE_ARG_POINTER(dateTimeString);
  *dateTimeString = nullptr;

  // We can't have a valid date with the year, month or day
  // being lower than 1.
  if (year < 1 || month < 1 || day < 1) {
    return NS_ERROR_INVALID_ARG;
  }
  if (dateFormatSelector < kDateFormatNone ||
      dateFormatSelector > kDateFormatWeekday ||
      timeFormatSelector < kTimeFormatNone ||
      timeFormatSelector > kTimeFormatNoSecondsForce24Hour) {
    return NS_ERROR_INVALID_ARG;
  }

  nsAutoString stringOut;
  if (dateFormatSelector == kDateFormatNone &&
      timeFormatSelector == kTimeFormatNone) {
    *dateTimeString = ToNewUnicode(stringOut);
    return NS_OK;
  }

  nsAutoCString locale;
  if (aLocale && *aLocale) {
    CopyUTF16toUTF8(nsDependentString(aLocale), locale);
    locale.ReplaceChar('_', '-');
  } else {
    AutoTArray<nsCString, 10> regionalPrefsLocales;
    LocaleService::GetInstance()->GetRegionalPrefsLocales(
        regionalPrefsLocales);
    if (!regionalPrefsLocales.IsEmpty()) {
      locale.Assign(regionalPrefsLocales[0]);
    }
  }
  if (locale.IsEmpty()) {
    locale.AssignLiteral("en-US");
  }

  tm tmTime;
  memset(&tmTime, 0, sizeof(tmTime));
  tmTime.tm_year = year - 1900;
  tmTime.tm_mon = month - 1;
  tmTime.tm_mday = day;
  tmTime.tm_hour = hour;
  tmTime.tm_min = minute;
  tmTime.tm_sec = second;
  tmTime.tm_yday = tmTime.tm_wday = 0;
  tmTime.tm_isdst = -1;
  time_t timetTime = mktime(&tmTime);

  double unixEpochMs;
  if ((time_t)-1 != timetTime) {
    unixEpochMs = double(timetTime) * PR_MSEC_PER_SEC;
  } else {
    // if mktime fails (e.g. year <= 1970), then try NSPR.
    PRTime prtime;
    char string[32];
    SprintfLiteral(string, "%.2d/%.2d/%d %.2d:%.2d:%.2d", month, day, year,
                   hour, minute, second);
    if (PR_SUCCESS != PR_ParseTimeString(string, false, &prtime)) {
      return NS_ERROR_INVALID_ARG;
    }
    unixEpochMs = double(prtime / PR_USEC_PER_MSEC);
  }

  mozilla::UniquePtr<DateTimeFormat> format;
  nsresult rv =
      CreateFormat(locale, dateFormatSelector, timeFormatSelector, format);
  NS_ENSURE_SUCCESS(rv, rv);

  stringOut.SetLength(127);
  mozilla::intl::nsTStringToBufferAdapter buffer(stringOut);
  NS_ENSURE_TRUE(format->TryFormat(unixEpochMs, buffer).isOk(),
                 NS_ERROR_FAILURE);

  *dateTimeString = ToNewUnicode(stringOut);
  return NS_OK;
}

NS_IMETHODIMP
nsScriptableDateFormat::FormatDate(const char16_t* locale,
                                   int32_t dateFormatSelector, int32_t year,
                                   int32_t month, int32_t day,
                                   char16_t** dateString) {
  return FormatDateTime(locale, dateFormatSelector, kTimeFormatNone, year,
                        month, day, 0, 0, 0, dateString);
}

NS_IMETHODIMP
nsScriptableDateFormat::FormatTime(const char16_t* locale,
                                   int32_t timeFormatSelector, int32_t hour,
                                   int32_t minute, int32_t second,
                                   char16_t** timeString) {
  return FormatDateTime(locale, kDateFormatNone, timeFormatSelector, 1999, 1, 1,
                        hour, minute, second, timeString);
}

nsresult NS_NewScriptableDateFormat(nsISupports* aOuter, REFNSIID aIID,
                                    void** aResult) {
  if (aOuter) {
    return NS_ERROR_NO_AGGREGATION;
  }
  RefPtr<nsScriptableDateFormat> result = new nsScriptableDateFormat();
  return result->QueryInterface(aIID, aResult);
}
