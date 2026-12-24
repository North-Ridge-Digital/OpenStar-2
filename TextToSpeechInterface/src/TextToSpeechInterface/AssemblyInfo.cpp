// AssemblyInfo.cpp - assembly attributes, as read from the original with
// Assembly.GetCustomAttributesData() (32-bit PowerShell).
#include "Stdafx.h"

using namespace System;
using namespace System::Reflection;
using namespace System::Runtime::CompilerServices;
using namespace System::Runtime::InteropServices;
using namespace System::Security::Permissions;

[assembly:AssemblyTitleAttribute("TextToSpeechInterface")];
[assembly:AssemblyDescriptionAttribute("")];
[assembly:AssemblyConfigurationAttribute("")];
[assembly:AssemblyCompanyAttribute("")];
[assembly:AssemblyProductAttribute("TextToSpeechInterface")];
[assembly:AssemblyCopyrightAttribute("Copyright (c)  2015")];
[assembly:AssemblyTrademarkAttribute("")];

// The original used the VC template's "1.0.*"; pinned to the value it produced.
[assembly:AssemblyVersionAttribute("1.0.6123.27617")];

[assembly:ComVisible(false)];
[assembly:CLSCompliantAttribute(true)];

#pragma warning(push)
#pragma warning(disable : 4947)   // RequestMinimum is obsolete in .NET 4 (still emitted by VC10's template)
[assembly:SecurityPermission(SecurityAction::RequestMinimum, UnmanagedCode = true)];
#pragma warning(pop)
