// VizRemotingService.h - the Viz device plugin that hosts the .NET remoting service
// (native class CVizRemotingService, NativeCppClass Size = 12 = evRegisterTotalSize(12)).
#pragma once

#include "CString.h"
#include "RemotingService.h"

class CVizRemotingService
{
    // private static (mangled ?PLUGIN_NAME@CVizRemotingService@@0PBDB, '0' = private static)
    static const char* const PLUGIN_NAME;     // .data 0x10016004 -> "VizRemotingService"
    static const char* const PLUGIN_FOLDER;   // .data 0x10016008 -> ""
    static const char* const PLUGIN_INFO;     // .data 0x1001600C -> ""

public:
    static int Register();

    CVizRemotingService();
    ~CVizRemotingService();

    void OnSave();
    void OnExecPerField();
    void OnCommand(int nID);
    void OnChanged(int iVarID);
    void OnUpdateUI();
    void* Execute(int iChannel, int iCommand, void* pvCommandData);

    // Queue a Viz command for the render thread and wait until OnExecPerField has run it.
    static bool SendCommand(char* buffer, CString** answer);

    // offset 0: the "name" string parameter (filled by Viz, registration order).
    char* m_name;
    // offset 4 (IL: gcroot at this + 4).
    gcroot<RemotingService^> m_service;
    // offset 8: set by PLUGIN_INIT_FUNCTION once the constructor returned without an exception;
    // every other entry point is a no-op while it is false. INFERRED name.
    bool m_bConstructed;
};
