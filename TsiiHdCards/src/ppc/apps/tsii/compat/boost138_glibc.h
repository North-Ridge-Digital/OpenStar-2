/*
 * Force-included (-include) into every C++ unit of the rebuild only. Not part of the
 * original sources: glibc >= 2.16 <time.h> defines the C11 macro TIME_UTC, which breaks
 * boost 1.38's enum boost::xtime_clock_types { TIME_UTC = 1, ... } (boost/thread/xtime.hpp).
 * glibc 2.6 on the card had no such macro.
 */
#ifndef OS2_BOOST138_GLIBC_H
#define OS2_BOOST138_GLIBC_H
#include <time.h>
#undef TIME_UTC
#endif
