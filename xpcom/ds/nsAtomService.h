/* -*- Mode: C++; tab-width: 8; indent-tabs-mode: nil; c-basic-offset: 2 -*- */
/* vim: set ts=8 sts=2 et sw=2 tw=80: */
/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef __nsAtomService_h
#define __nsAtomService_h

#include "nsIAtom.h"
#include "nsIAtomService.h"
#include "mozilla/AlreadyAddRefed.h"
#include "mozilla/Attributes.h"

class nsAtom;

// The 52 nsIAtom for a 153 atom; one object per atom while it is referenced.
already_AddRefed<nsIAtom> NS_GetAtomAdapter(nsAtom* aAtom);

// The 153 atom with the string of a 52 nsIAtom.
already_AddRefed<nsAtom> NS_AtomFromAdapter(nsIAtom* aAtom);

class nsAtomService final : public nsIAtomService
{
public:
  nsAtomService();
  NS_DECL_THREADSAFE_ISUPPORTS

  NS_DECL_NSIATOMSERVICE

private:
  ~nsAtomService() {}
};

#endif
