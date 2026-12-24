// I2SceneTransitionInfo.cpp - reconstructed from I2SceneTransitionInfo.evp (TWC i2 7.0.0.19713, VC9) and its PDB.
// Original: d:\buildsrc\tags\7.0.0-release\viz-plugins\I2SceneTransitionInfo\I2SceneTransitionInfo.cpp (PDB source list).
// Every function carries its address in the original image; raw output: decomp_native/I2SceneTransitionInfo/.
#include "I2SceneTransitionInfo.h"
#include <new>

// 0x10003010
char const * const CI2SceneTransitionInfo::PLUGIN_NAME = "I2SceneTransitionInfo";

// 0x10003014
char const * const CI2SceneTransitionInfo::PLUGIN_FOLDER = "I2";

// 0x10003018
char const * const CI2SceneTransitionInfo::PLUGIN_INFO =
    "                                   I2SceneTransitionInfo\n"
    "\n"
    "Purpose:\n"
    "\tThe I2SceneTransitionInfo plugin is used to specify details of the scene's initial\n"
    "   transition that should be skipped if the scene is to be played more than once.  These\n"
    "   settings have no effect the first time the scene is played.  On subsequent plays, the\n"
    "   scene will begin at the Initial Pause Point, thereby skipping any transition animations\n"
    "   before that point.  The Initial Offset Frames field can be used to lengthen (for\n"
    "   positive values) or shorten (for negative values) the length of time skipped.\n"
    "\n"
    "\n"
    "Placement:\n"
    "\tThe I2SceneTransitionInfo plugin can be placed anywhere in the scene tree, as long \n"
    "\tas it is not the child of a DataObject plugin.\n"
    "\n"
    "\n"
    "Parameters:\n"
    "\tInitial Pause Point Name: the name of the pause point which marks the end of all the\n"
    "   initial transitions for the scene. \n"
    "\n"
    "\tInitial Offset Frames: the number of frames after the initial pause point that should\n"
    "   be skipped.  This can be positive or negative. \n";

// 0x100018b0 public: void __thiscall CI2SceneTransitionInfo::OnUpdateUI(void)
void CI2SceneTransitionInfo::OnUpdateUI()
{
}

// 0x100018c0 public: void __thiscall CI2SceneTransitionInfo::OnChanged(int)
void CI2SceneTransitionInfo::OnChanged(int iVarID)
{
}

// 0x100018d0 public: void __thiscall CI2SceneTransitionInfo::OnCommand(int)
void CI2SceneTransitionInfo::OnCommand(int nID)
{
}

// 0x100018e0 public: void __thiscall CI2SceneTransitionInfo::OnExecPerField(void)
void CI2SceneTransitionInfo::OnExecPerField()
{
}

// 0x100018f0 public: void __thiscall CI2SceneTransitionInfo::OnSave(void)
void CI2SceneTransitionInfo::OnSave()
{
}

// 0x10001900 public: __thiscall CI2SceneTransitionInfo::~CI2SceneTransitionInfo(void)
CI2SceneTransitionInfo::~CI2SceneTransitionInfo()
{
}

// 0x10001910 public: __thiscall CI2SceneTransitionInfo::CI2SceneTransitionInfo(void)
CI2SceneTransitionInfo::CI2SceneTransitionInfo()
{
}

// 0x10001920 public: static int __cdecl CI2SceneTransitionInfo::Register(void)
int CI2SceneTransitionInfo::Register()
{
  evRegisterPlugin(PLUGIN_NAME);
  evRegisterPluginFolder(PLUGIN_FOLDER);
  evRegisterPluginType(2);
  evRegisterParameterString("InitialPausePointName", "Initial Pause Point Name", "", 24, 32, "");
  evRegisterParameterInt("InitialOffsetFrames", "Initial Offset Frames", 0, -108000, 108000);
  evRegisterInfoText("info", PLUGIN_INFO);
  evRegisterTotalSize(8);
  return 0;
}

// ------------------------------------------------------------------ plugin entry points
// 0x100019c0 _PLUGIN_SAVE
PLUGINFUNC void PLUGIN_SAVE(void *pData)
{
    static_cast<CI2SceneTransitionInfo*>(pData)->OnSave();
}

// 0x100019e0 _PLUGIN_GUI_STATUS
PLUGINFUNC void PLUGIN_GUI_STATUS(void *pData)
{
    static_cast<CI2SceneTransitionInfo*>(pData)->OnUpdateUI();
}

// 0x10001a00 _PLUGIN_CHANGED_CALLBACK
PLUGINFUNC void PLUGIN_CHANGED_CALLBACK(void *pData, int iVarID)
{
    static_cast<CI2SceneTransitionInfo*>(pData)->OnChanged(iVarID);
}

// 0x10001a20 _PLUGIN_EXEC_ACTION
PLUGINFUNC void PLUGIN_EXEC_ACTION(void *pData, int nID)
{
    static_cast<CI2SceneTransitionInfo*>(pData)->OnCommand(nID);
}

// 0x10001a40 _PLUGIN_EXEC_PER_FIELD
PLUGINFUNC void PLUGIN_EXEC_PER_FIELD(void *pData)
{
    static_cast<CI2SceneTransitionInfo*>(pData)->OnExecPerField();
}

// 0x10001a60 _PLUGIN_CLEANUP_FUNCTION
PLUGINFUNC void PLUGIN_CLEANUP_FUNCTION(void *pData)
{
    static_cast<CI2SceneTransitionInfo*>(pData)->~CI2SceneTransitionInfo();
}

// 0x10001a80 _PLUGIN_INIT_FUNCTION
PLUGINFUNC void PLUGIN_INIT_FUNCTION(void *pData)
{
    new (pData) CI2SceneTransitionInfo;
}

// 0x10001aa0 _PLUGIN_INIT
PLUGINFUNC void PLUGIN_INIT()
{
    CI2SceneTransitionInfo::Register();
}
