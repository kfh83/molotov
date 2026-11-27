/* -*- Mode: C++; tab-width: 8; indent-tabs-mode: nil; c-basic-offset: 2 -*- */
/* vim: set ts=8 sts=2 et sw=2 tw=80: */
/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
// IWYU pragma: private, include "nsISupports.h"

#ifndef nsISupportsBase_h__
#define nsISupportsBase_h__

#ifndef nscore_h___
#  include "nscore.h"
#endif

#ifndef nsID_h__
#  include "nsID.h"
#endif

#include "js/GCAnnotations.h"

/*@{*/
/**
 * IID for the nsISupports interface
 * {00000000-0000-0000-c000-000000000046}
 *
 * To maintain binary compatibility with COM's IUnknown, we define the IID
 * of nsISupports to be the same as that of COM's IUnknown.
 */
#define NS_ISUPPORTS_IID_STR "00000000-0000-0000-c000-000000000046"

#define NS_ISUPPORTS_IID                             \
  {0x00000000,                                       \
   0x0000,                                           \
   0x0000,                                           \
   {0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46}}

/**
 * Basic component object model interface. Objects which implement
 * this interface support runtime interface discovery (QueryInterface)
 * and a reference counted memory model (AddRef/Release). This is
 * modelled after the win32 IUnknown API.
 */
class NS_NO_VTABLE nsISupports {
 public:
  NS_INLINE_DECL_STATIC_IID(NS_ISUPPORTS_IID)

  /* Used by ToJSValue to check which scriptable interface is implemented. */
  using ScriptableInterfaceType = nsISupports;

  /**
   * @name Methods
   */

  //@{
  /**
   * A run time mechanism for interface discovery.
   * @param aIID [in] A requested interface IID
   * @param aInstancePtr [out] A pointer to an interface pointer to
   * receive the result.
   * @return <b>NS_OK</b> if the interface is supported by the associated
   * instance, <b>NS_NOINTERFACE</b> if it is not.
   *
   * aInstancePtr must not be null.
   */
  JS_HAZ_CAN_RUN_SCRIPT NS_IMETHOD QueryInterface(const nsIID& aIID,
                                                  void** aInstancePtr) = 0;
  /**
   * Increases the reference count for this interface.
   * The associated instance will not be deleted unless
   * the reference count is returned to zero.
   *
   * @return The resulting reference count.
   */
  NS_IMETHOD_(MozExternalRefCountType) AddRef(void) = 0;

  /**
   * Decreases the reference count for this interface.
   * Generally, if the reference count returns to zero,
   * the associated instance is deleted.
   *
   * @return The resulting reference count.
   */
  NS_IMETHOD_(MozExternalRefCountType) Release(void) = 0;

  //@}
};
/*@}*/

/* Use this macro when declaring classes that implement this interface. */
#define NS_DECL_NSISUPPORTS                                                \
  NS_IMETHOD QueryInterface(const nsIID& aIID, void** aInstancePtr)        \
      override;                                                            \
  NS_IMETHOD_(MozExternalRefCountType) AddRef(void) override;              \
  NS_IMETHOD_(MozExternalRefCountType) Release(void) override;

/* Use this macro when declaring the members of this interface when the
   class doesn't implement the interface. This is useful for forwarding. */
#define NS_DECL_NON_VIRTUAL_NSISUPPORTS                           \
  nsresult QueryInterface(const nsIID& aIID, void** aInstancePtr); \
  nsresult_(MozExternalRefCountType) AddRef(void);                \
  nsresult_(MozExternalRefCountType) Release(void);

/* Use this macro to declare functions that forward the behavior of this
 * interface to another object. */
#define NS_FORWARD_NSISUPPORTS(_to)                                          \
  NS_IMETHOD QueryInterface(const nsIID& aIID, void** aInstancePtr)          \
      override {                                                             \
    return _to QueryInterface(aIID, aInstancePtr);                           \
  }                                                                          \
  NS_IMETHOD_(MozExternalRefCountType) AddRef(void) override {               \
    return _to AddRef();                                                     \
  }                                                                          \
  NS_IMETHOD_(MozExternalRefCountType) Release(void) override {              \
    return _to Release();                                                    \
  }

/* Use this macro to declare functions that forward the behavior of this
 * interface to another object in a safe way. */
#define NS_FORWARD_SAFE_NSISUPPORTS(_to)                                     \
  NS_IMETHOD QueryInterface(const nsIID& aIID, void** aInstancePtr)          \
      override {                                                             \
    return !_to ? NS_ERROR_NULL_POINTER : _to->QueryInterface(aIID,         \
                                                              aInstancePtr); \
  }                                                                          \
  NS_IMETHOD_(MozExternalRefCountType) AddRef(void) override;                \
  NS_IMETHOD_(MozExternalRefCountType) Release(void) override;

#endif
