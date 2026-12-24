// I2Stats.cpp - reconstructed from I2Stats.evp (TWC i2 7.0.0.19713, VC9) and its PDB.
// Original: d:\buildsrc\tags\7.0.0-release\viz-plugins\I2Stats\I2Stats.cpp (PDB source list).
// Every function carries its address in the original image; raw output: decomp_native/I2Stats/.
#include "I2Stats.h"
#include <new>

// 0x10003010
char const * const CI2Stats::PLUGIN_NAME = "I2Stats";

// 0x10003014
char const * const CI2Stats::PLUGIN_FOLDER = "I2";

// 0x10003018
char const * const CI2Stats::PLUGIN_INFO =
    "                                   I2Stats\n"
    "\n"
    "Purpose:\n"
    "\tThe I2Stats plugin is used to display a statistical information from \n"
    "\tan image sequence.\n"
    "\n"
    "Placement:\n"
    "\tThe I2DataPoint plugin can be placed anywhere in the scene tree, as\n"
    "\tlong as it is not the child of a DataObject plugin.\n"
    "\n"
    "\n"
    "Usage:\n"
    "\tOn the I2DataPoint container make sure there are DataObject and\n"
    "\tControlDPObject plugins.  The DataObject plugin should have the data\n"
    "\ttype set to 'LocalImageSequenceStats'. The ControlDPObject \n"
    "\tshould be in Direct VALUES mode. \n"
    "\t\n"
    "\n"
    "Parameters:\n"
    "\tImage Clip Container: The container that contains the I2ImageSequence \n"
    "\tplugin for which you want stats.\n"
    "\t\n"
    "\t\n"
    "Errors:\n"
    "\t\n"
    "\tmissing required DataObject plugin:\n"
    "\t\tThe DataObject plugin is missing.\n"
    "\t\t\n"
    "\tmissing required ControlDPObject plugin:\n"
    "\t\tThe ControlDPObject plugin is missing.\n"
    "\n"
    "\tImage Clip Container not valid:\n"
    "\t\tThe 'Image Clip Container' container is not set.\n"
    "\t\n"
    "\tImage Clip Container is not a valid I2ImageSequence:\n"
    "\t\tThe 'Image Clip Container' has errors or is not of type I2ImageSequence.\n"
    "\t\n"
    "\tDataObject is not of type 'LocalImageSequenceStats':\n"
    "\t\tThe DataObject plugin should have the data type set to \n"
    "\t\t'LocalImageSequenceStats'.\n";

// 0x100018b0 public: void __thiscall CI2Stats::OnUpdateUI(void)
void CI2Stats::OnUpdateUI()
{
}

// 0x100018c0 public: void __thiscall CI2Stats::OnChanged(int)
void CI2Stats::OnChanged(int iVarID)
{
}

// 0x100018d0 public: void __thiscall CI2Stats::OnCommand(int)
void CI2Stats::OnCommand(int nID)
{
}

// 0x100018e0 public: void __thiscall CI2Stats::OnExecPerField(void)
void CI2Stats::OnExecPerField()
{
}

// 0x100018f0 public: void __thiscall CI2Stats::OnSave(void)
void CI2Stats::OnSave()
{
}

// 0x10001900 public: __thiscall CI2Stats::~CI2Stats(void)
CI2Stats::~CI2Stats()
{
}

// 0x10001910 public: __thiscall CI2Stats::CI2Stats(void)
CI2Stats::CI2Stats()
{
}

// 0x10001920 public: static int __cdecl CI2Stats::Register(void)
int CI2Stats::Register()
{
  evRegisterPlugin(PLUGIN_NAME);
  evRegisterPluginFolder(PLUGIN_FOLDER);
  evRegisterPluginType(2);
  evRegisterParameterContainer("ImageClipContainer", "Image Clip Container", (char *)"");
  evRegisterInfoText("info", PLUGIN_INFO);
  evRegisterTotalSize(4);
  return 0;
}

// ------------------------------------------------------------------ plugin entry points
// 0x10001990 _PLUGIN_SAVE
PLUGINFUNC void PLUGIN_SAVE(void *pData)
{
    static_cast<CI2Stats*>(pData)->OnSave();
}

// 0x100019b0 _PLUGIN_GUI_STATUS
PLUGINFUNC void PLUGIN_GUI_STATUS(void *pData)
{
    static_cast<CI2Stats*>(pData)->OnUpdateUI();
}

// 0x100019d0 _PLUGIN_CHANGED_CALLBACK
PLUGINFUNC void PLUGIN_CHANGED_CALLBACK(void *pData, int iVarID)
{
    static_cast<CI2Stats*>(pData)->OnChanged(iVarID);
}

// 0x100019f0 _PLUGIN_EXEC_ACTION
PLUGINFUNC void PLUGIN_EXEC_ACTION(void *pData, int nID)
{
    static_cast<CI2Stats*>(pData)->OnCommand(nID);
}

// 0x10001a10 _PLUGIN_EXEC_PER_FIELD
PLUGINFUNC void PLUGIN_EXEC_PER_FIELD(void *pData)
{
    static_cast<CI2Stats*>(pData)->OnExecPerField();
}

// 0x10001a30 _PLUGIN_CLEANUP_FUNCTION
PLUGINFUNC void PLUGIN_CLEANUP_FUNCTION(void *pData)
{
    static_cast<CI2Stats*>(pData)->~CI2Stats();
}

// 0x10001a50 _PLUGIN_INIT_FUNCTION
PLUGINFUNC void PLUGIN_INIT_FUNCTION(void *pData)
{
    new (pData) CI2Stats;
}

// 0x10001a70 _PLUGIN_INIT
PLUGINFUNC void PLUGIN_INIT()
{
    CI2Stats::Register();
}
