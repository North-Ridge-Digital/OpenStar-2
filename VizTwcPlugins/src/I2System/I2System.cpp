// I2System.cpp - reconstructed from I2System.evp (TWC i2 7.0.0.19713, VC9) and its PDB.
// Original: d:\buildsrc\tags\7.0.0-release\viz-plugins\I2System\I2System.cpp (PDB source list).
// Every function carries its address in the original image; raw output: decomp_native/I2System/.
#include "I2System.h"
#include <new>

// 0x10003010
char const * const CI2System::PLUGIN_NAME = "I2System";

// 0x10003014
char const * const CI2System::PLUGIN_FOLDER = "I2";

// 0x10003018
char const * const CI2System::PLUGIN_INFO =
    "                                   I2System\n"
    "\n"
    "Purpose:\n";

// 0x100018b0 public: void __thiscall CI2System::OnUpdateUI(void)
void CI2System::OnUpdateUI()
{
}

// 0x100018c0 public: void __thiscall CI2System::OnChanged(int)
void CI2System::OnChanged(int iVarID)
{
}

// 0x100018d0 public: void __thiscall CI2System::OnCommand(int)
void CI2System::OnCommand(int nID)
{
}

// 0x100018e0 public: void __thiscall CI2System::OnExecPerField(void)
void CI2System::OnExecPerField()
{
}

// 0x100018f0 public: void __thiscall CI2System::OnSave(void)
void CI2System::OnSave()
{
}

// 0x10001900 public: __thiscall CI2System::~CI2System(void)
CI2System::~CI2System()
{
}

// 0x10001910 public: __thiscall CI2System::CI2System(void)
CI2System::CI2System()
{
}

// 0x10001920 public: static int __cdecl CI2System::Register(void)
int CI2System::Register()
{
  evRegisterPlugin(PLUGIN_NAME);
  evRegisterPluginFolder(PLUGIN_FOLDER);
  evRegisterPluginType(2);
  evRegisterInfoText("info", PLUGIN_INFO);
  evRegisterTotalSize(4);
  return 0;
}

// ------------------------------------------------------------------ plugin entry points
// 0x10001980 _PLUGIN_SAVE
PLUGINFUNC void PLUGIN_SAVE(void *pData)
{
    static_cast<CI2System*>(pData)->OnSave();
}

// 0x100019a0 _PLUGIN_GUI_STATUS
PLUGINFUNC void PLUGIN_GUI_STATUS(void *pData)
{
    static_cast<CI2System*>(pData)->OnUpdateUI();
}

// 0x100019c0 _PLUGIN_CHANGED_CALLBACK
PLUGINFUNC void PLUGIN_CHANGED_CALLBACK(void *pData, int iVarID)
{
    static_cast<CI2System*>(pData)->OnChanged(iVarID);
}

// 0x100019e0 _PLUGIN_EXEC_ACTION
PLUGINFUNC void PLUGIN_EXEC_ACTION(void *pData, int nID)
{
    static_cast<CI2System*>(pData)->OnCommand(nID);
}

// 0x10001a00 _PLUGIN_EXEC_PER_FIELD
PLUGINFUNC void PLUGIN_EXEC_PER_FIELD(void *pData)
{
    static_cast<CI2System*>(pData)->OnExecPerField();
}

// 0x10001a20 _PLUGIN_CLEANUP_FUNCTION
PLUGINFUNC void PLUGIN_CLEANUP_FUNCTION(void *pData)
{
    static_cast<CI2System*>(pData)->~CI2System();
}

// 0x10001a40 _PLUGIN_INIT_FUNCTION
PLUGINFUNC void PLUGIN_INIT_FUNCTION(void *pData)
{
    new (pData) CI2System;
}

// 0x10001a60 _PLUGIN_INIT
PLUGINFUNC void PLUGIN_INIT()
{
    CI2System::Register();
}
