// CString.h - an ANSI copy of a managed string for the SDK calls (native class, 4 bytes,
// metadata: NativeCppClass CString, Size = 4). Not MFC's CString.
#pragma once

class CString
{
public:
    // IL 0x10001000 CString.{ctor}: Marshal::StringToHGlobalAnsi
    CString(System::String^ value)
    {
        m_psz = (char*)System::Runtime::InteropServices::Marshal::StringToHGlobalAnsi(value).ToPointer();
    }

    // IL 0x10002588 CString.{dtor}: Marshal::FreeHGlobal
    ~CString()
    {
        System::Runtime::InteropServices::Marshal::FreeHGlobal(System::IntPtr(m_psz));
    }

    // IL 0x100025a4 CString..PAD (operator char*)
    operator char*() { return m_psz; }
    // IL 0x100025b8 CString..PBD (operator const char*)
    operator const char*() const { return m_psz; }

private:
    char* m_psz;
};
