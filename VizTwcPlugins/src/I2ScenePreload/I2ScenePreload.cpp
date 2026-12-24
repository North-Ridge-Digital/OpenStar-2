// I2ScenePreload.cpp - reconstructed from I2ScenePreload.evp (the 3D Crew's i2 7.4.1.19905 plugin build, VC9; new in 7.4.x, absent from the 7.1.0 unit) and its PDB.
// Original: d:\buildsrc\tags\7.4.1-release\viz-plugins\I2ScenePreload\I2ScenePreload.cpp (PDB source list).
// Every function carries its address in the original image; raw output: decomp_native/I2ScenePreload/.
#include "I2ScenePreload.h"
#include <new>

// 0x10003010
char const * const CI2ScenePreload::PLUGIN_NAME = "I2ScenePreload";

// 0x10003014
char const * const CI2ScenePreload::PLUGIN_FOLDER = "I2";

// 0x10003018
char const * const CI2ScenePreload::PLUGIN_INFO =
    "                           I2ScenePreload\n"
    "\n"
    " This plugin is used to alter the scene's preload time. \n"
    "   \n"
    " Setting 'Use Start Time' to 'on' tells Render Controller to preload the next\n"
    " scene at this scene's start time (rather than using the generic Preroll\n"
    " setting).\n"
    "   \n"
    " If this plugin is not included or 'Use Start Time' is set to 'off', \n"
    " the default preload time is used (which is the next scene's start time\n"
    " minus the generic Preroll).\n"
    "   \n";

// 0x100018b0 public: void __thiscall CI2ScenePreload::OnUpdateUI(void)
void CI2ScenePreload::OnUpdateUI()
{
}

// 0x100018c0 public: void __thiscall CI2ScenePreload::OnChanged(int)
void CI2ScenePreload::OnChanged(int iVarID)
{
}

// 0x100018d0 public: void __thiscall CI2ScenePreload::OnCommand(int)
void CI2ScenePreload::OnCommand(int nID)
{
}

// 0x100018e0 public: void __thiscall CI2ScenePreload::OnExecPerField(void)
void CI2ScenePreload::OnExecPerField()
{
}

// 0x100018f0 public: void __thiscall CI2ScenePreload::OnSave(void)
void CI2ScenePreload::OnSave()
{
}

// 0x10001900 public: __thiscall CI2ScenePreload::~CI2ScenePreload(void)
CI2ScenePreload::~CI2ScenePreload()
{
}

// 0x10001910 public: __thiscall CI2ScenePreload::CI2ScenePreload(void)
CI2ScenePreload::CI2ScenePreload()
{
}

// 0x10001920 public: static int __cdecl CI2ScenePreload::Register(void)
int CI2ScenePreload::Register()
{
  evRegisterPlugin(PLUGIN_NAME);
  evRegisterPluginFolder(PLUGIN_FOLDER);
  evRegisterPluginType(2);
  evRegisterParameterBool("UseStartTime", "Use Start Time   ", true);
  evRegisterInfoText("info", PLUGIN_INFO);
  evRegisterTotalSize(1);
  return 0;
}

// ------------------------------------------------------------------ plugin entry points
// 0x10001990 _PLUGIN_SAVE
PLUGINFUNC void PLUGIN_SAVE(void *pData)
{
    static_cast<CI2ScenePreload*>(pData)->OnSave();
}

// 0x100019b0 _PLUGIN_GUI_STATUS
PLUGINFUNC void PLUGIN_GUI_STATUS(void *pData)
{
    static_cast<CI2ScenePreload*>(pData)->OnUpdateUI();
}

// 0x100019d0 _PLUGIN_CHANGED_CALLBACK
PLUGINFUNC void PLUGIN_CHANGED_CALLBACK(void *pData, int iVarID)
{
    static_cast<CI2ScenePreload*>(pData)->OnChanged(iVarID);
}

// 0x100019f0 _PLUGIN_EXEC_ACTION
PLUGINFUNC void PLUGIN_EXEC_ACTION(void *pData, int nID)
{
    static_cast<CI2ScenePreload*>(pData)->OnCommand(nID);
}

// 0x10001a10 _PLUGIN_EXEC_PER_FIELD
PLUGINFUNC void PLUGIN_EXEC_PER_FIELD(void *pData)
{
    static_cast<CI2ScenePreload*>(pData)->OnExecPerField();
}

// 0x10001a30 _PLUGIN_CLEANUP_FUNCTION
PLUGINFUNC void PLUGIN_CLEANUP_FUNCTION(void *pData)
{
    static_cast<CI2ScenePreload*>(pData)->~CI2ScenePreload();
}

// 0x10001a50 _PLUGIN_INIT_FUNCTION
PLUGINFUNC void PLUGIN_INIT_FUNCTION(void *pData)
{
    new (pData) CI2ScenePreload;
}

// 0x10001a70 _PLUGIN_INIT
PLUGINFUNC void PLUGIN_INIT()
{
    CI2ScenePreload::Register();
}
