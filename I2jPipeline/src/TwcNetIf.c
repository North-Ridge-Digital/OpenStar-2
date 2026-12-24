/* ===========================================================================
 * TwcNetIf.c -- Win32 IP Helper network-interface enumeration helpers.
 *
 * Purpose in the pipeline
 * -----------------------
 * Lets the pipeline configuration name network interfaces by their Windows
 * friendly name ("Local Area Connection", ...) instead of a literal IP: the
 * I2jPipeline command line (e.g. --bcstinif / --encoutif) is passed through
 * TwcNetIfs_ConvertNetIfFriendlyName which replaces a friendly name with the
 * adapter's first IPv4 unicast address and can also yield an interface index
 * string.  TwcNetIfs_Dump prints the full adapter report (debug).
 *
 * Key data structures
 * -------------------
 * struct TwcNetIfs_s { PIP_ADAPTER_ADDRESSES addresses; }  (defined at
 * ../I2jGstLib/TwcNetIf.c:24 -- private to this CU; header typedef is
 * incomplete).  TwcNetIf is an incomplete type in DWARF: the .c passes
 * IP_ADAPTER_ADDRESSES pointers as TwcNetIf * (see TwcNetIfs_FindByFriendlyName
 * return).  Win32 layout used below (32-bit IP_ADAPTER_ADDRESSES):
 * Length+0, IfIndex+4, Next+8, AdapterName+12, FirstUnicastAddress+16, ...
 * IP_ADAPTER_UNICAST_ADDRESS: Length+0, Flags+4, Next+8, Address.lpSockaddr+12.
 *
 * GStreamer hooks
 * ---------------
 * None (Win32 IP Helper API: GetAdaptersAddresses).
 *
 * Traceability
 * ------------
 * Binary : G:/i2cards/intellistar2hd/Program Files/TWC/I2JrPipeline/I2JPipeline.exe
 *          (PE32 i386 MinGW/GCC 4.7.0, DWARF v2, image base 0x400000)
 * CU     : ../I2jGstLib/TwcNetIf.c (DWARF .debug_info CU)
 * Raw    : decomp_raw/hd/TwcNetIf.c (Hex-Rays 9.4 export)
 * Functions are __cdecl (dropped).  Hex-Rays' bogus (I2JPipeline *) /
 * (TwcGstThreadInfo *) casts on glib calls are decompiler artifacts and are
 * dropped.  Raw-offset field accesses are mapped to Win32 struct members at
 * the same offsets (INFER where the incomplete TwcNetIf type forced a cast).
 * =========================================================================== */

#include <stdio.h>        /* printf, puts, putchar */
#include <stdlib.h>       /* mbstowcs */
#include <wchar.h>        /* wcscmp */
#include <glib.h>         /* g_malloc, g_free, g_strdup_printf, g_printerr */
#include <winsock2.h>     /* SOCKET_ADDRESS etc. (must precede windows.h) */
#include <ws2tcpip.h>
#include <windows.h>
#include <iptypes.h>
#include <iphlpapi.h>     /* GetAdaptersAddresses */
#include "TwcNetIf.h"

/* ../I2jGstLib/TwcNetIf.c:24 -- private struct (header typedef is opaque).
 * Guarded by the umbrella's TWCTAG macro (F1 dedupe). */
#ifndef TWCTAG_TwcNetIfs_s_DEFINED
#define TWCTAG_TwcNetIfs_s_DEFINED
struct TwcNetIfs_s {
    PIP_ADAPTER_ADDRESSES addresses;   /* +0 snapshot list head */
};
#endif /* TWCTAG_TwcNetIfs_s_DEFINED */

/* ---------------------------------------------------------------------------
 * TwcNetIfs_Init  @ 0x42bfcc .. 0x42c084
 * (src ../I2jGstLib/TwcNetIf.c:32)
 * Two-pass GetAdaptersAddresses snapshot (first call sizes the buffer).
 * self == NULL allocates the wrapper.  Returns self, or NULL when the query
 * fails or no adapter data exists.
 * --------------------------------------------------------------------------- */
TwcNetIfs *TwcNetIfs_Init(TwcNetIfs *self)
{
  TwcNetIfs *result;
  PIP_ADAPTER_ADDRESSES adapterAddresses;
  ULONG outBufLen;

  result = self;
  outBufLen = 0;
  GetAdaptersAddresses(0, 0x10u /* GAA_FLAG_INCLUDE_PREFIX */, NULL, NULL,
                       &outBufLen);
  if ( outBufLen == 0 )
    return NULL;
  adapterAddresses = (PIP_ADAPTER_ADDRESSES)g_malloc(outBufLen);
  if ( GetAdaptersAddresses(0, 0x10u, NULL, adapterAddresses, &outBufLen)
       != 0 /* NO_ERROR */ )
  {
    g_free(adapterAddresses);
    return NULL;
  }
  if ( self == NULL )
    result = (TwcNetIfs *)g_malloc(sizeof(TwcNetIfs));
  result->addresses = adapterAddresses;
  return result;
}

/* ---------------------------------------------------------------------------
 * TwcNetIfs_Destroy  @ 0x42c084 .. 0x42c0a7
 * (src ../I2jGstLib/TwcNetIf.c:75)
 * Free the adapter snapshot and the wrapper (always frees self).
 * --------------------------------------------------------------------------- */
void TwcNetIfs_Destroy(TwcNetIfs *self)
{
  if ( self->addresses != NULL )
    g_free(self->addresses);
  g_free(self);
}

/* ---------------------------------------------------------------------------
 * TwcNetIfs_Dump  @ 0x42c0a8 .. 0x42c481
 * (src ../I2jGstLib/TwcNetIf.c:85)
 * Print the full IP Helper adapter report (close to the MSDN
 * GetAdaptersAddresses sample): per-adapter unicast/anycast/multicast/DNS
 * counts, suffixes, physical address, flags, MTU, ifType, oper status, IPv6
 * index, all 16 zone indices and prefix count.
 * --------------------------------------------------------------------------- */
void TwcNetIfs_Dump(TwcNetIfs *self)
{
  PIP_ADAPTER_ADDRESSES i;

  for ( i = self->addresses; i != NULL; i = i->Next )
  {
    PIP_ADAPTER_UNICAST_ADDRESS uni;
    PIP_ADAPTER_ANYCAST_ADDRESS any;
    PIP_ADAPTER_MULTICAST_ADDRESS mcast;
    PIP_ADAPTER_DNS_SERVER_ADDRESS dns;
    PIP_ADAPTER_PREFIX prefix;
    int n;

    printf("\tLength of the IP_ADAPTER_ADDRESS struct: %ld\n", i->Length);
    printf("\tIfIndex (IPv4 interface): %u\n", i->IfIndex);
    printf("\tAdapter name: %s\n", i->AdapterName);

    uni = i->FirstUnicastAddress;
    if ( uni != NULL )
    {
      for ( n = 0; uni != NULL; uni = uni->Next )
        ++n;
      printf("\tNumber of Unicast Addresses: %d\n", n);
    }
    else
      puts("\tNo Unicast Addresses");

    any = i->FirstAnycastAddress;
    if ( any != NULL )
    {
      for ( n = 0; any != NULL; any = any->Next )
        ++n;
      printf("\tNumber of Anycast Addresses: %d\n", n);
    }
    else
      puts("\tNo Anycast Addresses");

    mcast = i->FirstMulticastAddress;
    if ( mcast != NULL )
    {
      for ( n = 0; mcast != NULL; mcast = mcast->Next )
        ++n;
      printf("\tNumber of Multicast Addresses: %d\n", n);
    }
    else
      puts("\tNo Multicast Addresses");

    dns = i->FirstDnsServerAddress;
    if ( dns != NULL )
    {
      for ( n = 0; dns != NULL; dns = dns->Next )
        ++n;
      printf("\tNumber of DNS Server Addresses: %d\n", n);
    }
    else
      puts("\tNo DNS Server Addresses");

    printf("\tDNS Suffix: %wS\n", i->DnsSuffix);
    printf("\tDescription: %wS\n", i->Description);
    printf("\tFriendly name: %wS\n", i->FriendlyName);
    if ( i->PhysicalAddressLength != 0 )
    {
      int j;
      printf("\tPhysical address: ");
      for ( j = 0; j < (int)i->PhysicalAddressLength; ++j )
      {
        if ( j == (int)i->PhysicalAddressLength - 1 )
          printf("%.2X\n", i->PhysicalAddress[j]);
        else
          printf("%.2X-", i->PhysicalAddress[j]);
      }
    }
    printf("\tFlags: %ld\n", i->Flags);
    printf("\tMtu: %lu\n", i->Mtu);
    printf("\tIfType: %ld\n", i->IfType);
    printf("\tOperStatus: %ld\n", i->OperStatus);
    printf("\tIpv6IfIndex (IPv6 interface): %u\n", i->Ipv6IfIndex);
    printf("\tZoneIndices (hex): ");
    for ( n = 0; n < 16; ++n )
      printf("%lx ", i->ZoneIndices[n]);
    putchar(10);

    prefix = i->FirstPrefix;
    if ( prefix != NULL )
    {
      for ( n = 0; prefix != NULL; prefix = prefix->Next )
        ++n;
      printf("\tNumber of IP Adapter Prefix entries: %d\n", n);
    }
    else
      puts("\tNumber of IP Adapter Prefix entries: 0");
    putchar(10);
  }
}

/* ---------------------------------------------------------------------------
 * TwcNetIfs_FindByFriendlyName  @ 0x42c484 .. 0x42c4f1
 * (src ../I2jGstLib/TwcNetIf.c:182)
 * Convert `name` to a wide string and linear-search the adapter list for an
 * equal FriendlyName.  Returns the adapter (as the opaque TwcNetIf *), or
 * NULL.  (Raw decompilation shows the Win32 list walk unrolled per field.)
 * --------------------------------------------------------------------------- */
TwcNetIf *TwcNetIfs_FindByFriendlyName(TwcNetIfs *self, gchar *name)
{
  PIP_ADAPTER_ADDRESSES addresses;
  wchar_t wname[262];

  mbstowcs(wname, name, 0x100u);
  addresses = self->addresses;
  if ( addresses == NULL )
    return NULL;
  while ( wcscmp(wname, addresses->FriendlyName) != 0 )
  {
    addresses = addresses->Next;
    if ( addresses == NULL )
      return NULL;
  }
  return (TwcNetIf *)addresses;
}

/* ---------------------------------------------------------------------------
 * TwcNetIfs_ConvertNetIfFriendlyName  @ 0x42c4f4 .. 0x42c5d3
 * (src ../I2jGstLib/TwcNetIf.c:204)
 * If *str is a friendly name of a known adapter: replace *str (g_free'ing the
 * old string) with the dotted-quad of the adapter's first IPv4 unicast address
 * and, when ifIndex != NULL, set *ifIndex to "0.x.y.z" built from the
 * adapter's IfIndex bytes (0 + IfIndex>>16, >>8, &0xff -- INFER: the Win32
 * IfIndex of an IPv4 interface carries the interface address in its low
 * bytes; the leading "0." octet is part of the string as decompiled).
 * --------------------------------------------------------------------------- */
void TwcNetIfs_ConvertNetIfFriendlyName(TwcNetIfs *netifs, gchar **str,
                                        gchar **ifIndex)
{
  PIP_ADAPTER_ADDRESSES a;
  PIP_ADAPTER_UNICAST_ADDRESS uni;
  struct sockaddr *sa;

  if ( *str == NULL )
    return;
  a = (PIP_ADAPTER_ADDRESSES)TwcNetIfs_FindByFriendlyName(netifs, *str);
  if ( a == NULL )
    return;

  for ( uni = a->FirstUnicastAddress; uni != NULL; uni = uni->Next )
  {
    sa = uni->Address.lpSockaddr;
    if ( sa->sa_family == 2 /* AF_INET */ )
      break;
  }
  if ( uni != NULL )
  {
    /* first IPv4 unicast address: bytes 4..7 of struct sockaddr_in */
    const unsigned char *sin = (const unsigned char *)sa;
    gchar *ip = g_strdup_printf("%d.%d.%d.%d", sin[4], sin[5], sin[6], sin[7]);
    if ( ip != NULL )
    {
      g_printerr("NetIf \"%s\" converted to %s\n", *str, ip);
      g_free(*str);
      *str = ip;
    }
  }
  if ( ifIndex != NULL )
    *ifIndex = g_strdup_printf("%d.%d.%d.%d", 0,
                               (unsigned)((a->IfIndex >> 16) & 0xFF),
                               (unsigned)((a->IfIndex >> 8) & 0xFF),
                               (unsigned)(a->IfIndex & 0xFF));
}

/* ---------------------------------------------------------------------------
 * TwcNetIf_GetIpV4Addr  @ 0x42c5d4 .. 0x42c628
 * (src ../I2jGstLib/TwcNetIf.c:234)
 * Dotted-quad of the adapter's first IPv4 unicast address (g_strdup'ed), or
 * NULL when the adapter has no IPv4 unicast address.
 * INFER: TwcNetIf is an incomplete type in DWARF; the offsets in the raw
 * decompilation (+16 FirstUnicastAddress, +12 lpSockaddr, +8 Next) identify
 * the object as IP_ADAPTER_ADDRESSES (see file header).
 * --------------------------------------------------------------------------- */
gchar *TwcNetIf_GetIpV4Addr(TwcNetIf *self_)
{
  PIP_ADAPTER_ADDRESSES a = (PIP_ADAPTER_ADDRESSES)self_;
  PIP_ADAPTER_UNICAST_ADDRESS uni;
  struct sockaddr *sa;

  for ( uni = a->FirstUnicastAddress; uni != NULL; uni = uni->Next )
  {
    sa = uni->Address.lpSockaddr;
    if ( sa->sa_family == 2 /* AF_INET */ )
      break;
  }
  if ( uni == NULL )
    return NULL;
  {
    const unsigned char *sin = (const unsigned char *)sa;
    return g_strdup_printf("%d.%d.%d.%d", sin[4], sin[5], sin[6], sin[7]);
  }
}

/* ---------------------------------------------------------------------------
 * TwcNetIf_GetIfIndex  @ 0x42c628 .. 0x42c664
 * (src ../I2jGstLib/TwcNetIf.c:261)
 * "0.x.y.z" string built from the adapter's IfIndex (see
 * TwcNetIfs_ConvertNetIfFriendlyName).  Always succeeds (g_strdup'ed).
 * --------------------------------------------------------------------------- */
gchar *TwcNetIf_GetIfIndex(TwcNetIf *self_)
{
  PIP_ADAPTER_ADDRESSES a = (PIP_ADAPTER_ADDRESSES)self_;

  return g_strdup_printf("%d.%d.%d.%d", 0,
                         (unsigned)((a->IfIndex >> 16) & 0xFF),
                         (unsigned)((a->IfIndex >> 8) & 0xFF),
                         (unsigned)(a->IfIndex & 0xFF));
}
