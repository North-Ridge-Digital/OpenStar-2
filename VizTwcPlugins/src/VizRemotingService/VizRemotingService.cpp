// VizRemotingService.cpp - Viz device plugin (evRegisterPluginType(10)) that publishes the
// Viz.Remoting object model over .NET remoting (tcp port 2901, URI "Viz") and executes the
// Viz commands that remoting calls need on the render thread.
//
// Every function cites the RVA of its IL body (image base 0x10000000), see
// decomp_raw/VizRemotingService/VizRemotingService.il. The PLUGIN_* exports are native thunks
// (decomp_native, 6-byte jmp stubs 0x10001b80..0x100024a0) into these managed bodies.
#include "stdafx.h"
#include "VizRemotingService.h"
#include "Lock.h"
#include "RemoteInterface.h"

using namespace System;

const char* const CVizRemotingService::PLUGIN_NAME = "VizRemotingService";
const char* const CVizRemotingService::PLUGIN_FOLDER = "";
const char* const CVizRemotingService::PLUGIN_INFO = "";

// ------------------------------------------------------------------ command queue
// A remoting call runs on a remoting worker thread; Viz may only be driven from the render
// thread. SendCommand queues the command and blocks on an event; OnExecPerField (called from
// PLUGIN_EXEC_PER_CYCLE) drains the queue with EVEREST::send_command and signals the event.

// native struct cmd, NativeCppClass Size = 16 (field use in IL 0x1000147c / 0x10001578)
struct cmd
{
    char* buffer;        // +0  the Viz command
    CString** answer;    // +4  receives a new CString with the answer (caller deletes)
    bool* result;        // +8  receives send_command() != 0
    HANDLE hEvent;       // +12 manual-reset event, signalled when done
};

// globals with dynamic initializers ??__Ecmds (IL 0x100068b0) and ??__EgLock (IL 0x100068d4)
std::queue<cmd> cmds;
Lock gLock;

// IL 0x1000147c
void CVizRemotingService::OnExecPerField()
{
    cmd c;
    for (;;)
    {
        gLock.Enter();
        if (cmds.size() == 0)
        {
            gLock.Exit();
            break;
        }
        c = cmds.front();
        cmds.pop();
        gLock.Exit();

        const char* answer = NULL;
        *c.result = EVEREST::send_command(c.buffer, &answer) != 0;
        if (*c.result && answer != NULL)
            *c.answer = new CString(gcnew String(answer));
        SetEvent(c.hEvent);
    }
}

// IL 0x10001578. The event handle is never closed (as in the original).
bool CVizRemotingService::SendCommand(char* buffer, CString** answer)
{
    gLock.Enter();
    bool result = false;
    cmd c;
    c.buffer = buffer;
    c.answer = answer;
    c.hEvent = CreateEventA(NULL, TRUE, FALSE, NULL);
    c.result = &result;
    cmds.push(c);
    gLock.Exit();
    if (WaitForSingleObject(c.hEvent, INFINITE) != WAIT_OBJECT_0)
    {
        *answer = NULL;
        return false;
    }
    return result;
}

// ------------------------------------------------------------------ plugin class

// IL 0x10001178
int CVizRemotingService::Register()
{
    evRegisterPlugin(PLUGIN_NAME);
    evRegisterPluginFolder(PLUGIN_FOLDER);
    evRegisterPluginType(10);   // device plugin: addressed as DEVICE*<n> (see docs/VIZ_REMOTING_SERVICE.md)
    evRegisterParameterString("name", "name", "Remoting Service", 25, 30, "A-Za-z0-9_/;*");
    evRegisterInfoText("info", PLUGIN_INFO);
    evRegisterTotalSize(12);
    return 0;
}

// IL 0x10001308: open tcp port 2901 and publish the managed VizRemotingService type as the
// SingleCall well-known object "Viz" (tcp://<host>:2901/Viz).
CVizRemotingService::CVizRemotingService()
{
    TRACE("CVizRemotingService::CVizRemotingService:\n");
    System::Runtime::Remoting::Channels::Tcp::TcpChannel^ channel = nullptr;
    channel = gcnew System::Runtime::Remoting::Channels::Tcp::TcpChannel(2901);
    m_service = gcnew RemotingService(VizRemotingService::typeid, "Viz", channel);
    m_service->Start();
}

// IL 0x10001394
CVizRemotingService::~CVizRemotingService()
{
    if (static_cast<RemotingService^>(m_service) != nullptr)
    {
        m_service->Stop();
        m_service = nullptr;
    }
}

// IL 0x100011d8
void CVizRemotingService::OnSave()
{
    TRACE("CVizRemotingService::OnSave:\n");
}

// IL 0x100011f4
void CVizRemotingService::OnCommand(int nID)
{
}

// IL 0x10001204
void CVizRemotingService::OnChanged(int iVarID)
{
}

// IL 0x10001214
void CVizRemotingService::OnUpdateUI()
{
}

// IL 0x10001224: device command dispatch. 27 returns a pointer to a function-static
// capability word that is always 0; 36 and everything else return NULL.
void* CVizRemotingService::Execute(int iChannel, int iCommand, void* pvCommandData)
{
    static unsigned int capabilities = 0;   // ?capabilities@?1??Execute@... = 0
    switch (iCommand)
    {
    case 27:
        return &capabilities;
    case 36:
        return NULL;
    }
    return NULL;
}

// ------------------------------------------------------------------ plugin entry points
// The byte at offset 8 (m_bConstructed) guards every entry point but INIT/INIT_FUNCTION.

// IL 0x10001250, export thunk 0x10001b80
PLUGINFUNC void PLUGIN_INIT()
{
    CVizRemotingService::Register();
}

// IL 0x100013fc, export thunk 0x10001d80. A managed exception from the constructor (for
// example: port 2901 in use) is printed to the Viz console and leaves the instance inert.
PLUGINFUNC void PLUGIN_INIT_FUNCTION(void* pData)
{
    try
    {
        static_cast<CVizRemotingService*>(pData)->m_bConstructed = false;
        new (pData) CVizRemotingService;
        static_cast<CVizRemotingService*>(pData)->m_bConstructed = true;
    }
    catch (Exception^ e)
    {
        EVEREST::viz_printf("Error\n");
        // The original passes the managed String^ itself through the varargs (IL: __arglist(
        // ex.ToString())). v143 rejects a handle in a native vararg call, so the text is
        // converted to ANSI first: same intent, deviation recorded in the doc.
        CString text(e->ToString());
        EVEREST::viz_printf("%s\n", (const char*)text);
    }
}

// IL 0x1000145c, export thunk 0x10001d90
PLUGINFUNC void PLUGIN_CLEANUP_FUNCTION(void* pData)
{
    CVizRemotingService* p = static_cast<CVizRemotingService*>(pData);
    if (p->m_bConstructed)
        p->~CVizRemotingService();
}

// IL 0x10001264, export thunk 0x10001b90. Not declared in the 2.8 SDK headers.
PLUGINFUNC void* PLUGIN_DEVICE_CMD(void* pData, int iChannel, int iCommand, void* pvCommandData)
{
    CVizRemotingService* p = static_cast<CVizRemotingService*>(pData);
    if (!p->m_bConstructed)
        return NULL;
    return p->Execute(iChannel, iCommand, pvCommandData);
}

// IL 0x10001558, export thunk 0x100024a0. Not declared in the 2.8 SDK headers.
PLUGINFUNC void PLUGIN_EXEC_PER_CYCLE(void* pData)
{
    CVizRemotingService* p = static_cast<CVizRemotingService*>(pData);
    if (p->m_bConstructed)
        p->OnExecPerField();
}

// IL 0x10001288, export thunk 0x10001ba0
PLUGINFUNC void PLUGIN_EXEC_ACTION(void* pData, int nID)
{
    CVizRemotingService* p = static_cast<CVizRemotingService*>(pData);
    if (p->m_bConstructed)
        p->OnCommand(nID);
}

// IL 0x100012a8, export thunk 0x10001bb0
PLUGINFUNC void PLUGIN_CHANGED_CALLBACK(void* pData, int iVarID)
{
    CVizRemotingService* p = static_cast<CVizRemotingService*>(pData);
    if (p->m_bConstructed)
        p->OnChanged(iVarID);
}

// IL 0x100012c8, export thunk 0x10001bc0
PLUGINFUNC void PLUGIN_GUI_STATUS(void* pData)
{
    CVizRemotingService* p = static_cast<CVizRemotingService*>(pData);
    if (p->m_bConstructed)
        p->OnUpdateUI();
}

// IL 0x100012e8, export thunk 0x10001bd0
PLUGINFUNC void PLUGIN_SAVE(void* pData)
{
    CVizRemotingService* p = static_cast<CVizRemotingService*>(pData);
    if (p->m_bConstructed)
        p->OnSave();
}
