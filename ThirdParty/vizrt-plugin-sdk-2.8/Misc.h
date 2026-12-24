/*! @file
    @brief this file is part of the viz pluginlib.
 */

/* ============================================================================= *
 *                                                                               *
 *  Copyright 2006 PEAK software technologies GmbH                               *
 *  All Rights Reserved.                                                         *
 *                                                                               *
 *  This is PROPRIETARY SOURCE CODE of PEAK software technologies GmbH;          *
 *  the contents of this file may not be disclosed to third parties, copied or   *
 *  duplicated in any form, in whole or in part, without the prior written       *
 *  permission of PEAK software technologies GmbH                                *
 *                                                                               *
 * ============================================================================= */

/*  CAUTION: 
 *  --------
 *  This file contains no user-modifiable data
 *  Under no circumstances change anything in this file without an
 *  explicit order from an employee of PEAK software technologies GmbH
 *
 */

#ifndef __MISC_H__
#define __MISC_H__

#include <stdio.h>
#include <math.h>
#include <ctype.h>

#if defined _WINNT | defined _LINUX
#ifndef fsqrt
    #include "evCommon.h"   // --> defines fsqrt
#endif
#endif




inline void DataParamSave(unsigned char* ptr, bool val)
{
    *(bool*)ptr = val;
}
inline void DataParamSave(unsigned char* ptr, char val)
{
    *(char*)ptr = val;
}
inline void DataParamSave(unsigned char* ptr, unsigned char val)
{
    *ptr = val;
}
inline void DataParamSave(unsigned char* ptr, short val)
{
#if defined _WINNT || defined _LINUX
    *(short*)ptr = ((val << 8) & 0xff00) | ((val >> 8) & 0xff);
#else
    *(short*)ptr = val;
#endif
}
inline void DataParamSave(unsigned char* ptr, unsigned short val)
{
#if defined _WINNT || defined _LINUX
    *(unsigned short*)ptr = ((val << 8) & 0xff00) | ((val >> 8) & 0xff);
#else
    *(unsigned short*)ptr = val;
#endif
}
inline void DataParamSave(unsigned char* ptr, int val)
{
#if defined _WINNT || defined _LINUX
    *(int*)ptr = (val >> 24) | ((val&0x00ff0000) >> 8) | ((val&0x0000ff00) << 8) | (val << 24);
#else
    *(int*)ptr = val;
#endif
}
inline void DataParamSave(unsigned char* ptr, unsigned int val)
{
#if defined _WINNT || defined _LINUX
    *(unsigned int*)ptr = (val >> 24) | ((val&0x00ff0000) >> 8) | ((val&0x0000ff00) << 8) | (val << 24);
#else
    *(unsigned int*)ptr = val;
#endif
}
inline void DataParamSave(unsigned char* ptr, long val)
{
#if defined _WINNT || defined _LINUX
    *(long*)ptr = (val >> 24) | ((val&0x00ff0000) >> 8) | ((val&0x0000ff00) << 8) | (val << 24);
#else
    *(long*)ptr = val;
#endif
}
inline void DataParamSave(unsigned char* ptr, unsigned long val)
{
#if defined _WINNT || defined _LINUX
    *(unsigned long*)ptr = (val >> 24) | ((val&0x00ff0000) >> 8) | ((val&0x0000ff00) << 8) | (val << 24);
#else
    *(unsigned long*)ptr = val;
#endif
}
inline void DataParamSave(unsigned char* ptr, float val)
{
    DataParamSave(ptr, *((unsigned long*)&val));
}

inline void DataParamLoad(unsigned char* ptr, char& val)
{
    val = *(char*)ptr;
}
inline void DataParamLoad(unsigned char* ptr, unsigned char& val)
{
    val = *(unsigned char*)ptr;
}
inline void DataParamLoad(unsigned char* ptr, short& val)
{
    val = *(short*)ptr;
#if defined _WINNT || defined _LINUX
    val = ((val << 8) & 0xff00) | ((val >> 8) & 0xff);
#endif
}
inline void DataParamLoad(unsigned char* ptr, unsigned short& val)
{
    val = *(unsigned short*)ptr;
#if defined _WINNT || defined _LINUX
    val = ((val << 8) & 0xff00) | ((val >> 8) & 0xff);
#endif
}
inline void DataParamLoad(unsigned char* ptr, int& val)
{
    val = *(int*)ptr;
#if defined _WINNT || defined _LINUX
    val = (val >> 24) | ((val&0x00ff0000) >> 8) | ((val&0x0000ff00) << 8) | (val << 24);
#endif
}
inline void DataParamLoad(unsigned char* ptr, unsigned int& val)
{
    val = *(unsigned int*)ptr;
#if defined _WINNT || defined _LINUX
    val = (val >> 24) | ((val&0x00ff0000) >> 8) | ((val&0x0000ff00) << 8) | (val << 24);
#endif
}
inline void DataParamLoad(unsigned char* ptr, long& val)
{
    val = *(long*)ptr;
#if defined _WINNT || defined _LINUX
    val = (val >> 24) | ((val&0x00ff0000) >> 8) | ((val&0x0000ff00) << 8) | (val << 24);
#endif
}
inline void DataParamLoad(unsigned char* ptr, unsigned long& val)
{
    val = *(unsigned long*)ptr;
#if defined _WINNT || defined _LINUX
    val = (val >> 24) | ((val&0x00ff0000) >> 8) | ((val&0x0000ff00) << 8) | (val << 24);
#endif
}
inline void DataParamLoad(unsigned char* ptr, float& val)
{
    DataParamLoad(ptr, *((unsigned long*)&val));
}



#endif
