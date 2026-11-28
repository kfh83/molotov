/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "nsGSettingsService.h"
#include "nsString.h"
#include "nsCOMPtr.h"
#include "nsComponentManagerUtils.h"
#include "nsIMutableArray.h"
#include "nsISupportsPrimitives.h"
#include "nsXPCOMCID.h"

#include <glib.h>
#include <gio/gio.h>

class nsGSettingsCollection final : public nsIGSettingsCollection {
 public:
  NS_DECL_ISUPPORTS
  NS_DECL_NSIGSETTINGSCOLLECTION

  explicit nsGSettingsCollection(GSettings* aSettings)
      : mSettings(aSettings), mKeys(nullptr) {}

 private:
  ~nsGSettingsCollection();

  bool KeyExists(const nsACString& aKey);
  bool SetValue(const nsACString& aKey, GVariant* aValue);

  GSettings* mSettings;
  char** mKeys;
};

nsGSettingsCollection::~nsGSettingsCollection() {
  g_strfreev(mKeys);
  g_object_unref(mSettings);
}

bool nsGSettingsCollection::KeyExists(const nsACString& aKey) {
  if (!mKeys) {
    GSettingsSchema* schema = nullptr;
    g_object_get(mSettings, "settings-schema", &schema, nullptr);
    if (!schema) {
      return false;
    }
    mKeys = g_settings_schema_list_keys(schema);
    g_settings_schema_unref(schema);
  }

  for (uint32_t i = 0; mKeys[i] != nullptr; i++) {
    if (aKey.Equals(mKeys[i])) {
      return true;
    }
  }

  return false;
}

bool nsGSettingsCollection::SetValue(const nsACString& aKey,
                                     GVariant* aValue) {
  g_variant_ref_sink(aValue);
  bool ok = false;
  if (KeyExists(aKey)) {
    GSettingsSchema* schema = nullptr;
    g_object_get(mSettings, "settings-schema", &schema, nullptr);
    if (schema) {
      GSettingsSchemaKey* key =
          g_settings_schema_get_key(schema, PromiseFlatCString(aKey).get());
      if (g_settings_schema_key_range_check(key, aValue)) {
        ok = g_settings_set_value(mSettings, PromiseFlatCString(aKey).get(),
                                  aValue);
      }
      g_settings_schema_key_unref(key);
      g_settings_schema_unref(schema);
    }
  }
  g_variant_unref(aValue);
  return ok;
}

NS_IMPL_ISUPPORTS(nsGSettingsCollection, nsIGSettingsCollection)

NS_IMETHODIMP
nsGSettingsCollection::SetString(const nsACString& aKey,
                                 const nsACString& aValue) {
  GVariant* value = g_variant_new_string(PromiseFlatCString(aValue).get());
  if (!value) {
    return NS_ERROR_OUT_OF_MEMORY;
  }
  return SetValue(aKey, value) ? NS_OK : NS_ERROR_FAILURE;
}

NS_IMETHODIMP
nsGSettingsCollection::SetBoolean(const nsACString& aKey, bool aValue) {
  GVariant* value = g_variant_new_boolean(aValue);
  if (!value) {
    return NS_ERROR_OUT_OF_MEMORY;
  }
  return SetValue(aKey, value) ? NS_OK : NS_ERROR_FAILURE;
}

NS_IMETHODIMP
nsGSettingsCollection::SetInt(const nsACString& aKey, int32_t aValue) {
  GVariant* value = g_variant_new_int32(aValue);
  if (!value) {
    return NS_ERROR_OUT_OF_MEMORY;
  }
  return SetValue(aKey, value) ? NS_OK : NS_ERROR_FAILURE;
}

NS_IMETHODIMP
nsGSettingsCollection::GetString(const nsACString& aKey,
                                 nsACString& aResult) {
  if (!KeyExists(aKey)) {
    return NS_ERROR_INVALID_ARG;
  }

  GVariant* value =
      g_settings_get_value(mSettings, PromiseFlatCString(aKey).get());
  if (!g_variant_is_of_type(value, G_VARIANT_TYPE_STRING) &&
      !g_variant_is_of_type(value, G_VARIANT_TYPE_OBJECT_PATH) &&
      !g_variant_is_of_type(value, G_VARIANT_TYPE_SIGNATURE)) {
    g_variant_unref(value);
    return NS_ERROR_FAILURE;
  }

  aResult.Assign(g_variant_get_string(value, nullptr));
  g_variant_unref(value);
  return NS_OK;
}

NS_IMETHODIMP
nsGSettingsCollection::GetBoolean(const nsACString& aKey, bool* aResult) {
  NS_ENSURE_ARG_POINTER(aResult);

  if (!KeyExists(aKey)) {
    return NS_ERROR_INVALID_ARG;
  }

  GVariant* value =
      g_settings_get_value(mSettings, PromiseFlatCString(aKey).get());
  if (!g_variant_is_of_type(value, G_VARIANT_TYPE_BOOLEAN)) {
    g_variant_unref(value);
    return NS_ERROR_FAILURE;
  }

  *aResult = !!g_variant_get_boolean(value);
  g_variant_unref(value);
  return NS_OK;
}

NS_IMETHODIMP
nsGSettingsCollection::GetInt(const nsACString& aKey, int32_t* aResult) {
  NS_ENSURE_ARG_POINTER(aResult);

  if (!KeyExists(aKey)) {
    return NS_ERROR_INVALID_ARG;
  }

  GVariant* value =
      g_settings_get_value(mSettings, PromiseFlatCString(aKey).get());
  if (!g_variant_is_of_type(value, G_VARIANT_TYPE_INT32)) {
    g_variant_unref(value);
    return NS_ERROR_FAILURE;
  }

  *aResult = g_variant_get_int32(value);
  g_variant_unref(value);
  return NS_OK;
}

NS_IMETHODIMP
nsGSettingsCollection::GetStringList(const nsACString& aKey,
                                     nsIArray** aResult) {
  if (!KeyExists(aKey)) {
    return NS_ERROR_INVALID_ARG;
  }

  nsCOMPtr<nsIMutableArray> items(do_CreateInstance(NS_ARRAY_CONTRACTID));
  if (!items) {
    return NS_ERROR_OUT_OF_MEMORY;
  }

  GVariant* value =
      g_settings_get_value(mSettings, PromiseFlatCString(aKey).get());
  if (!g_variant_is_of_type(value, G_VARIANT_TYPE_STRING_ARRAY)) {
    g_variant_unref(value);
    return NS_ERROR_FAILURE;
  }

  const gchar** gs_strings = g_variant_get_strv(value, nullptr);
  if (gs_strings) {
    for (const gchar** p = gs_strings; *p != nullptr; p++) {
      nsCOMPtr<nsISupportsCString> obj(
          do_CreateInstance(NS_SUPPORTS_CSTRING_CONTRACTID));
      if (obj) {
        obj->SetData(nsDependentCString(*p));
        items->AppendElement(obj);
      }
    }
    g_free(gs_strings);
  }
  items.forget(aResult);
  g_variant_unref(value);
  return NS_OK;
}

NS_IMPL_ISUPPORTS(nsGSettingsService, nsIGSettingsService)

NS_IMETHODIMP
nsGSettingsService::GetCollectionForSchema(
    const nsACString& aSchema, nsIGSettingsCollection** aCollection) {
  NS_ENSURE_ARG_POINTER(aCollection);

  GSettingsSchemaSource* source = g_settings_schema_source_get_default();
  if (!source) {
    return NS_ERROR_FAILURE;
  }
  GSettingsSchema* schema = g_settings_schema_source_lookup(
      source, PromiseFlatCString(aSchema).get(), TRUE);
  if (!schema) {
    return NS_ERROR_FAILURE;
  }
  g_settings_schema_unref(schema);

  GSettings* settings = g_settings_new(PromiseFlatCString(aSchema).get());
  RefPtr<nsGSettingsCollection> collection =
      new nsGSettingsCollection(settings);
  collection.forget(aCollection);
  return NS_OK;
}
