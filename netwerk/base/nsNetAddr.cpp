/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "nsNetAddr.h"
#include "nsString.h"
#include "mozilla/net/DNS.h"

using namespace mozilla::net;

NS_IMPL_ISUPPORTS(nsNetAddr, nsINetAddr)

NS_IMETHODIMP nsNetAddr::GetFamily(uint16_t* aFamily) {
  switch (mAddr.raw.family) {
    case AF_INET:
      *aFamily = nsINetAddr::FAMILY_INET;
      break;
    case AF_INET6:
      *aFamily = nsINetAddr::FAMILY_INET6;
      break;
#if defined(XP_UNIX)
    case AF_LOCAL:
      *aFamily = nsINetAddr::FAMILY_LOCAL;
      break;
#endif
    default:
      return NS_ERROR_UNEXPECTED;
  }

  return NS_OK;
}

NS_IMETHODIMP nsNetAddr::GetAddress(nsACString& aAddress) {
  if (!mAddr.ToString(aAddress)) {
    return NS_ERROR_UNEXPECTED;
  }

  return NS_OK;
}

NS_IMETHODIMP nsNetAddr::GetPort(uint16_t* aPort) {
  switch (mAddr.raw.family) {
    case AF_INET:
      *aPort = ntohs(mAddr.inet.port);
      break;
    case AF_INET6:
      *aPort = ntohs(mAddr.inet6.port);
      break;
#if defined(XP_UNIX)
    case AF_LOCAL:
      // There is no port number for local / connections.
      return NS_ERROR_NOT_AVAILABLE;
#endif
    default:
      return NS_ERROR_UNEXPECTED;
  }

  return NS_OK;
}

NS_IMETHODIMP nsNetAddr::GetFlow(uint32_t* aFlow) {
  switch (mAddr.raw.family) {
    case AF_INET6:
      *aFlow = ntohl(mAddr.inet6.flowinfo);
      break;
    case AF_INET:
#if defined(XP_UNIX)
    case AF_LOCAL:
#endif
      // only for IPv6
      return NS_ERROR_NOT_AVAILABLE;
    default:
      return NS_ERROR_UNEXPECTED;
  }

  return NS_OK;
}

NS_IMETHODIMP nsNetAddr::GetScope(uint32_t* aScope) {
  switch (mAddr.raw.family) {
    case AF_INET6:
      *aScope = ntohl(mAddr.inet6.scope_id);
      break;
    case AF_INET:
#if defined(XP_UNIX)
    case AF_LOCAL:
#endif
      // only for IPv6
      return NS_ERROR_NOT_AVAILABLE;
    default:
      return NS_ERROR_UNEXPECTED;
  }

  return NS_OK;
}

NS_IMETHODIMP nsNetAddr::GetIsV4Mapped(bool* aIsV4Mapped) {
  switch (mAddr.raw.family) {
    case AF_INET6:
      *aIsV4Mapped = IPv6ADDR_IS_V4MAPPED(&mAddr.inet6.ip);
      break;
    case AF_INET:
#if defined(XP_UNIX)
    case AF_LOCAL:
#endif
      // only for IPv6
      return NS_ERROR_NOT_AVAILABLE;
    default:
      return NS_ERROR_UNEXPECTED;
  }

  return NS_OK;
}

NS_IMETHODIMP nsNetAddr::GetNetAddr(NetAddr* aResult) {
  *aResult = mAddr;
  return NS_OK;
}

nsresult GetNetAddrFrom(nsINetAddr* aAddr, NetAddr* aResult) {
  if (NS_SUCCEEDED(aAddr->GetNetAddr(aResult))) {
    return NS_OK;
  }

  uint16_t family;
  nsresult rv = aAddr->GetFamily(&family);
  NS_ENSURE_SUCCESS(rv, rv);
  if (family != nsINetAddr::FAMILY_INET && family != nsINetAddr::FAMILY_INET6) {
    return NS_ERROR_NOT_IMPLEMENTED;
  }

  nsAutoCString address;
  rv = aAddr->GetAddress(address);
  NS_ENSURE_SUCCESS(rv, rv);
  uint16_t port;
  rv = aAddr->GetPort(&port);
  NS_ENSURE_SUCCESS(rv, rv);

  NetAddr addr;
  rv = addr.InitFromString(address);
  NS_ENSURE_SUCCESS(rv, rv);

  if (family == nsINetAddr::FAMILY_INET) {
    NS_ENSURE_TRUE(addr.raw.family == AF_INET, NS_ERROR_INVALID_ARG);
    addr.inet.port = htons(port);
  } else {
    NS_ENSURE_TRUE(addr.raw.family == AF_INET6, NS_ERROR_INVALID_ARG);
    uint32_t flow, scope;
    rv = aAddr->GetFlow(&flow);
    NS_ENSURE_SUCCESS(rv, rv);
    rv = aAddr->GetScope(&scope);
    NS_ENSURE_SUCCESS(rv, rv);
    addr.inet6.port = htons(port);
    addr.inet6.flowinfo = htonl(flow);
    addr.inet6.scope_id = htonl(scope);
  }

  *aResult = addr;
  return NS_OK;
}
