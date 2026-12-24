// I2ScrollerLinkedObject.cpp - reconstructed from I2ScrollerLinkedObject.evp (TWC i2 7.0.0.19713, VC9) and its PDB.
// Original: d:\buildsrc\tags\7.0.0-release\viz-plugins\I2ScrollerLinkedObject\I2ScrollerLinkedObject.cpp (PDB source list).
// Every function carries its address in the original image; raw output: decomp_native/I2ScrollerLinkedObject/.
#include "I2ScrollerLinkedObject.h"
#include <new>

// 0x10003010
char const * const CI2ScrollerLinkedObject::PLUGIN_NAME = "I2ScrollerLinkedObject";

// 0x10003014
char const * const CI2ScrollerLinkedObject::PLUGIN_FOLDER = "I2";

// 0x10003018
char const * const CI2ScrollerLinkedObject::PLUGIN_INFO = "";

// 0x100018b0 public: void __thiscall CI2ScrollerLinkedObject::OnUpdateUI(void)
void CI2ScrollerLinkedObject::OnUpdateUI()
{
}

// 0x100018c0 public: void __thiscall CI2ScrollerLinkedObject::OnChanged(int)
void CI2ScrollerLinkedObject::OnChanged(int iVarID)
{
}

// 0x100018d0 public: void __thiscall CI2ScrollerLinkedObject::OnCommand(int)
void CI2ScrollerLinkedObject::OnCommand(int nID)
{
}

// 0x100018e0 public: void __thiscall CI2ScrollerLinkedObject::OnExecPerField(void)
void CI2ScrollerLinkedObject::OnExecPerField()
{
}

// 0x100018f0 public: void __thiscall CI2ScrollerLinkedObject::OnSave(void)
void CI2ScrollerLinkedObject::OnSave()
{
}

// 0x10001900 public: __thiscall CI2ScrollerLinkedObject::~CI2ScrollerLinkedObject(void)
CI2ScrollerLinkedObject::~CI2ScrollerLinkedObject()
{
}

// 0x10001910 public: __thiscall CI2ScrollerLinkedObject::CI2ScrollerLinkedObject(void)
CI2ScrollerLinkedObject::CI2ScrollerLinkedObject()
{
}

// 0x10001920 public: static int __cdecl CI2ScrollerLinkedObject::Register(void)
int CI2ScrollerLinkedObject::Register()
{
  evRegisterPlugin(PLUGIN_NAME);
  evRegisterPluginFolder(PLUGIN_FOLDER);
  evRegisterPluginType(2);
  evRegisterParameterContainer("DataTableContainer", "DataTable Container", (char *)"");
  evRegisterInfoText("info", PLUGIN_INFO);
  evRegisterTotalSize(4);
  return 0;
}

// ------------------------------------------------------------------ plugin entry points
// 0x10001990 _PLUGIN_SAVE
PLUGINFUNC void PLUGIN_SAVE(void *pData)
{
    static_cast<CI2ScrollerLinkedObject*>(pData)->OnSave();
}

// 0x100019b0 _PLUGIN_GUI_STATUS
PLUGINFUNC void PLUGIN_GUI_STATUS(void *pData)
{
    static_cast<CI2ScrollerLinkedObject*>(pData)->OnUpdateUI();
}

// 0x100019d0 _PLUGIN_CHANGED_CALLBACK
PLUGINFUNC void PLUGIN_CHANGED_CALLBACK(void *pData, int iVarID)
{
    static_cast<CI2ScrollerLinkedObject*>(pData)->OnChanged(iVarID);
}

// 0x100019f0 _PLUGIN_EXEC_ACTION
PLUGINFUNC void PLUGIN_EXEC_ACTION(void *pData, int nID)
{
    static_cast<CI2ScrollerLinkedObject*>(pData)->OnCommand(nID);
}

// 0x10001a10 _PLUGIN_EXEC_PER_FIELD
PLUGINFUNC void PLUGIN_EXEC_PER_FIELD(void *pData)
{
    static_cast<CI2ScrollerLinkedObject*>(pData)->OnExecPerField();
}

// 0x10001a30 _PLUGIN_CLEANUP_FUNCTION
PLUGINFUNC void PLUGIN_CLEANUP_FUNCTION(void *pData)
{
    static_cast<CI2ScrollerLinkedObject*>(pData)->~CI2ScrollerLinkedObject();
}

// 0x10001a50 _PLUGIN_INIT_FUNCTION
PLUGINFUNC void PLUGIN_INIT_FUNCTION(void *pData)
{
    new (pData) CI2ScrollerLinkedObject;
}

// 0x10001a70 _PLUGIN_INIT
PLUGINFUNC void PLUGIN_INIT()
{
    CI2ScrollerLinkedObject::Register();
}
