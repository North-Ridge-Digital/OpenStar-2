// I2ImageSequence.cpp - reconstructed from I2ImageSequence.evp (TWC i2 7.0.0.19713, VC9) and its PDB.
// Original: d:\buildsrc\tags\7.0.0-release\viz-plugins\I2ImageSequence\I2ImageSequence.cpp (PDB source list).
// Every function carries its address in the original image; raw output: decomp_native/I2ImageSequence/.
#include "I2ImageSequence.h"
#include <new>

// 0x10003010
char const * const CI2ImageSequence::PLUGIN_NAME = "I2ImageSequence";

// 0x10003014
char const * const CI2ImageSequence::PLUGIN_FOLDER = "I2";

// 0x10003018
char const * const CI2ImageSequence::PLUGIN_INFO =
    "                               I2ImageSequence\n"
    "\n"
    "Purpose:\n"
    "\tThe I2ImageSequence plugin is used to display a time based sequence of\n"
    "\tgeo-referenced images over a map (radar & satellite imagery for example).\n"
    "\n"
    "\n"
    "Placement:\n"
    "\tThe I2ImageSequence plugin should be placed on a container underneath\n"
    "\tthe I2Map container. \n"
    "\n"
    "\n"
    "Usage:\n"
    "\tOn the I2ImageSequence container make sure there is a imageClip \n"
    "\tplugin.  The imageClip plugin must have the Geo Ref option 'on' and \n"
    "\tthe Memory Type set to 'Thread'\n"
    "\n"
    "\n"
    "Parameters:\n"
    "\tSequence Type: One of the published 'data types' of a sequence (Ex: \n"
    "\tRadar, Satellite, or SatRad).\n"
    "\t\n"
    "\t\n"
    "Errors:\n"
    "\t\n"
    "\tmissing required imageClip plugin:\n"
    "\t\tThe DataObject plugin is missing.\n"
    "\t\n"
    "\timageClip must have Geo Ref option on:\n"
    "\t\tThe imageClip GeoRef option should be enabled.\n"
    "\t\n"
    "\timageClip Memory Type option must be set to 'Thread':\n"
    "\t\tThe imageClip Memory Type option must be set to 'Thread'.\n"
    "\t\n"
    "\tmissing Sequence Type value:\n"
    "\t\tThe I2ImageSequence Sequence Type should be set.\n"
    "\t\n"
    "\tmissing Sequence Location value:\n"
    "\t\tThe I2ImageSequence Sequence Type should be set.\n"
    "\t\n"
    "\tmust be under an I2Map\n"
    "\t\tThe I2ImageSequence plugin should be placed on a container \n"
    "\t\tunderneath the I2Map container. \n";

// 0x100018b0 public: void __thiscall CI2ImageSequence::OnUpdateUI(void)
void CI2ImageSequence::OnUpdateUI()
{
}

// 0x100018c0 public: void __thiscall CI2ImageSequence::OnChanged(int)
void CI2ImageSequence::OnChanged(int iVarID)
{
}

// 0x100018d0 public: void __thiscall CI2ImageSequence::OnCommand(int)
void CI2ImageSequence::OnCommand(int nID)
{
}

// 0x100018e0 public: void __thiscall CI2ImageSequence::OnExecPerField(void)
void CI2ImageSequence::OnExecPerField()
{
}

// 0x100018f0 public: void __thiscall CI2ImageSequence::OnSave(void)
void CI2ImageSequence::OnSave()
{
}

// 0x10001900 public: __thiscall CI2ImageSequence::~CI2ImageSequence(void)
CI2ImageSequence::~CI2ImageSequence()
{
}

// 0x10001910 public: __thiscall CI2ImageSequence::CI2ImageSequence(void)
CI2ImageSequence::CI2ImageSequence()
{
}

// 0x10001920 public: static int __cdecl CI2ImageSequence::Register(void)
int CI2ImageSequence::Register()
{
  evRegisterPlugin(PLUGIN_NAME);
  evRegisterPluginFolder(PLUGIN_FOLDER);
  evRegisterPluginType(2);
  evRegisterParameterString("SequenceType", "Sequence Type", "", 32, 64, "");
  evRegisterInfoText("info", PLUGIN_INFO);
  evRegisterTotalSize(4);
  return 0;
}

// ------------------------------------------------------------------ plugin entry points
// 0x100019a0 _PLUGIN_SAVE
PLUGINFUNC void PLUGIN_SAVE(void *pData)
{
    static_cast<CI2ImageSequence*>(pData)->OnSave();
}

// 0x100019c0 _PLUGIN_GUI_STATUS
PLUGINFUNC void PLUGIN_GUI_STATUS(void *pData)
{
    static_cast<CI2ImageSequence*>(pData)->OnUpdateUI();
}

// 0x100019e0 _PLUGIN_CHANGED_CALLBACK
PLUGINFUNC void PLUGIN_CHANGED_CALLBACK(void *pData, int iVarID)
{
    static_cast<CI2ImageSequence*>(pData)->OnChanged(iVarID);
}

// 0x10001a00 _PLUGIN_EXEC_ACTION
PLUGINFUNC void PLUGIN_EXEC_ACTION(void *pData, int nID)
{
    static_cast<CI2ImageSequence*>(pData)->OnCommand(nID);
}

// 0x10001a20 _PLUGIN_EXEC_PER_FIELD
PLUGINFUNC void PLUGIN_EXEC_PER_FIELD(void *pData)
{
    static_cast<CI2ImageSequence*>(pData)->OnExecPerField();
}

// 0x10001a40 _PLUGIN_CLEANUP_FUNCTION
PLUGINFUNC void PLUGIN_CLEANUP_FUNCTION(void *pData)
{
    static_cast<CI2ImageSequence*>(pData)->~CI2ImageSequence();
}

// 0x10001a60 _PLUGIN_INIT_FUNCTION
PLUGINFUNC void PLUGIN_INIT_FUNCTION(void *pData)
{
    new (pData) CI2ImageSequence;
}

// 0x10001a80 _PLUGIN_INIT
PLUGINFUNC void PLUGIN_INIT()
{
    CI2ImageSequence::Register();
}
