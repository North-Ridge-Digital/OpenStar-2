// Stdafx.h - common includes (VC10 C++/CLI class-library layout).
#pragma once

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <wchar.h>

// ATL is needed by sphelper.h (CComPtr, CSpDynamicString); the original metadata carries
// ATL::CComPtr<ISpObjectTokenCategory> and the CAtlModule startup types.
#include <atlbase.h>
#include <sapi.h>
#pragma warning(push)
#pragma warning(disable : 4996)   // sphelper.h: GetVersionExW is deprecated
#include <sphelper.h>
#pragma warning(pop)
