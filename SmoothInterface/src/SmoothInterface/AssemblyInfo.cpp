// AssemblyInfo.cpp - assembly attributes as in the original metadata
// (decomp_raw/SmoothInterface/Properties/AssemblyInfo.cs).

using namespace System;
using namespace System::Reflection;
using namespace System::Runtime::CompilerServices;
using namespace System::Runtime::InteropServices;
using namespace System::Security::Permissions;

[assembly:AssemblyTitleAttribute("SmoothInterface")];
[assembly:AssemblyDescriptionAttribute("")];
[assembly:AssemblyConfigurationAttribute("")];
[assembly:AssemblyCompanyAttribute("twc")];
[assembly:AssemblyProductAttribute("SmoothInterface")];
[assembly:AssemblyCopyrightAttribute("Copyright (c) twc 2009")];
[assembly:AssemblyTrademarkAttribute("")];

// The original used the VC template's "1.0.*"; pinned to the value it produced.
[assembly:AssemblyVersionAttribute("1.0.6123.27619")];

[assembly:ComVisible(false)];
[assembly:CLSCompliantAttribute(true)];

#pragma warning(push)
#pragma warning(disable : 4947) // RequestMinimum is obsolete in .NET 4 (emitted by the VC9 template)
[assembly:SecurityPermission(SecurityAction::RequestMinimum, UnmanagedCode = true)];
#pragma warning(pop)
