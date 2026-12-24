// I2PlaylistScrollElementDesign.cpp - reconstructed from I2PlaylistScrollElementDesign.evp (TWC i2 7.0.0.19713, VC9) and its PDB.
// Original: d:\buildsrc\tags\7.0.0-release\viz-plugins\I2PlaylistScrollElementDesign\I2PlaylistScrollElementDesign.cpp (PDB source list).
// Every function carries its address in the original image; raw output: decomp_native/I2PlaylistScrollElementDesign/.
#include "I2PlaylistScrollElementDesign.h"
#include <new>

// 0x10003010
char const * const CI2PlaylistScrollElementDesign::PLUGIN_NAME = "I2PlaylistScrollElementDesign";

// 0x10003014
char const * const CI2PlaylistScrollElementDesign::PLUGIN_FOLDER = "I2";

// 0x10003018
char const * const CI2PlaylistScrollElementDesign::PLUGIN_INFO = "";

// 0x100018b0 public: void __thiscall CI2PlaylistScrollElementDesign::OnUpdateUI(void)
void CI2PlaylistScrollElementDesign::OnUpdateUI()
{
}

// 0x100018c0 public: void __thiscall CI2PlaylistScrollElementDesign::OnChanged(int)
void CI2PlaylistScrollElementDesign::OnChanged(int iVarID)
{
}

// 0x100018d0 public: void __thiscall CI2PlaylistScrollElementDesign::OnCommand(int)
void CI2PlaylistScrollElementDesign::OnCommand(int nID)
{
}

// 0x100018e0 public: void __thiscall CI2PlaylistScrollElementDesign::OnExecPerField(void)
void CI2PlaylistScrollElementDesign::OnExecPerField()
{
}

// 0x100018f0 public: void __thiscall CI2PlaylistScrollElementDesign::OnSave(void)
void CI2PlaylistScrollElementDesign::OnSave()
{
}

// 0x10001900 public: __thiscall CI2PlaylistScrollElementDesign::~CI2PlaylistScrollElementDesign(void)
CI2PlaylistScrollElementDesign::~CI2PlaylistScrollElementDesign()
{
}

// 0x10001910 public: __thiscall CI2PlaylistScrollElementDesign::CI2PlaylistScrollElementDesign(void)
CI2PlaylistScrollElementDesign::CI2PlaylistScrollElementDesign()
{
}

// 0x10001920 public: static int __cdecl CI2PlaylistScrollElementDesign::Register(void)
int CI2PlaylistScrollElementDesign::Register()
{
  evRegisterPlugin(PLUGIN_NAME);
  evRegisterPluginFolder(PLUGIN_FOLDER);
  evRegisterPluginType(2);
  evRegisterParameterContainer("TargetScrollerContainer", "Target Scroller Container", (char *)"");
  evRegisterInfoText("info", PLUGIN_INFO);
  evRegisterTotalSize(4);
  return 0;
}

// ------------------------------------------------------------------ plugin entry points
// 0x10001990 _PLUGIN_SAVE
PLUGINFUNC void PLUGIN_SAVE(void *pData)
{
    static_cast<CI2PlaylistScrollElementDesign*>(pData)->OnSave();
}

// 0x100019b0 _PLUGIN_GUI_STATUS
PLUGINFUNC void PLUGIN_GUI_STATUS(void *pData)
{
    static_cast<CI2PlaylistScrollElementDesign*>(pData)->OnUpdateUI();
}

// 0x100019d0 _PLUGIN_CHANGED_CALLBACK
PLUGINFUNC void PLUGIN_CHANGED_CALLBACK(void *pData, int iVarID)
{
    static_cast<CI2PlaylistScrollElementDesign*>(pData)->OnChanged(iVarID);
}

// 0x100019f0 _PLUGIN_EXEC_ACTION
PLUGINFUNC void PLUGIN_EXEC_ACTION(void *pData, int nID)
{
    static_cast<CI2PlaylistScrollElementDesign*>(pData)->OnCommand(nID);
}

// 0x10001a10 _PLUGIN_EXEC_PER_FIELD
PLUGINFUNC void PLUGIN_EXEC_PER_FIELD(void *pData)
{
    static_cast<CI2PlaylistScrollElementDesign*>(pData)->OnExecPerField();
}

// 0x10001a30 _PLUGIN_CLEANUP_FUNCTION
PLUGINFUNC void PLUGIN_CLEANUP_FUNCTION(void *pData)
{
    static_cast<CI2PlaylistScrollElementDesign*>(pData)->~CI2PlaylistScrollElementDesign();
}

// 0x10001a50 _PLUGIN_INIT_FUNCTION
PLUGINFUNC void PLUGIN_INIT_FUNCTION(void *pData)
{
    new (pData) CI2PlaylistScrollElementDesign;
}

// 0x10001a70 _PLUGIN_INIT
PLUGINFUNC void PLUGIN_INIT()
{
    CI2PlaylistScrollElementDesign::Register();
}
