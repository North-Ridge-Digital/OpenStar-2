// I2MovieClip.cpp - reconstructed from I2MovieClip.evp (TWC i2 7.0.0.19713, VC9) and its PDB.
// Original: d:\buildsrc\tags\7.0.0-release\viz-plugins\I2MovieClip\I2MovieClip.cpp (PDB source list).
// Every function carries its address in the original image; raw output: decomp_native/I2MovieClip/.
#include "I2MovieClip.h"
#include <new>

// 0x10003010
char const * const CI2MovieClip::PLUGIN_NAME = "I2MovieClip";

// 0x10003014
char const * const CI2MovieClip::PLUGIN_FOLDER = "I2";

// 0x10003018
char const * const CI2MovieClip::PLUGIN_INFO =
    "                                 I2MovieClip\n"
    "\n"
    "Purpose:\n"
    "\tThe I2MovieClip plugin is used to display an external movie along with\n"
    "\ta title and caption.  An external movie is a avi, mpeg or mov movie \n"
    "\tnot imported into the viz tree and managed externally.\n"
    "\n"
    "\n"
    "Placement:\n"
    "\tThe I2MovieClip plugin can be placed anywhere in the scene tree, \n"
    "\tas long as it is not the child of a DataObject plugin.\n"
    "\n"
    "\n"
    "Usage:\n"
    "\tOn the I2MovieClip container make sure there is a DataObject and \n"
    "\tControlDPObject plugin.  The DataObject plugin should have the data \n"
    "\ttype set to 'LocalMovieClip' and the ControlDPObject should be in\n"
    "\tDirect VALUES mode.  There should be one and only one MoViz plugin \n"
    "\tbeneath the I2MovieClip.  \n"
    "\n"
    "\n"
    "Parameters:\n"
    "\n"
    "\tMovie Container: The container that contains the MoViz plugin.\n"
    "\t\n"
    "\tPause Point Name: The name of a pause point in the default director \n"
    "\twhere the video will be started.\n"
    "\t\n"
    "\tInitial Delay (frames): The amount of time after the pause point \n"
    "\tstarts before playing the movie.\n"
    "\t\n"
    "\n"
    "Errors:\n"
    "\n"
    "\tmissing required DataObject plugin:\n"
    "\t\tThe DataObject plugin is missing.\n"
    "\t\t\n"
    "\tmissing required ControlDPObject plugin:\n"
    "\t\tThe ControlDPObject plugin is missing.\n"
    "\t\t\n"
    "\tmissing Movie Container value:\n"
    "\t\tThe Movie Container should contain a container with a MoViz \n"
    "\t\tplugin.\n"
    "\t\t\n"
    "\tMovie Container missing MoViz plugin:\n"
    "\t\tThe Movie Container should contain a container with a MoViz \n"
    "\t\tplugin.\n"
    "\t\t\n"
    "\tshould not be a weather point:\n"
    "\t\tThe WPoint plugin should not be used or The DataObject data\n"
    "\t\ttype should not be WeatherPoint.\n"
    "\t\t\n"
    "\tDataObject is not of type 'LocalMovieClip':\n"
    "\t\tThe DataObject type must be set to LocalMovieClip.\n"
    "\n"
    "\tPause Point Name is empty:\n"
    "\t\tThe 'Pause Point Name' paramter is not set\n";

// 0x100018b0 public: void __thiscall CI2MovieClip::OnUpdateUI(void)
void CI2MovieClip::OnUpdateUI()
{
}

// 0x100018c0 public: void __thiscall CI2MovieClip::OnChanged(int)
void CI2MovieClip::OnChanged(int iVarID)
{
}

// 0x100018d0 public: void __thiscall CI2MovieClip::OnCommand(int)
void CI2MovieClip::OnCommand(int nID)
{
}

// 0x100018e0 public: void __thiscall CI2MovieClip::OnExecPerField(void)
void CI2MovieClip::OnExecPerField()
{
}

// 0x100018f0 public: void __thiscall CI2MovieClip::OnSave(void)
void CI2MovieClip::OnSave()
{
}

// 0x10001900 public: __thiscall CI2MovieClip::~CI2MovieClip(void)
CI2MovieClip::~CI2MovieClip()
{
}

// 0x10001910 public: __thiscall CI2MovieClip::CI2MovieClip(void)
CI2MovieClip::CI2MovieClip()
{
}

// 0x10001920 public: static int __cdecl CI2MovieClip::Register(void)
int CI2MovieClip::Register()
{
  evRegisterPlugin(PLUGIN_NAME);
  evRegisterPluginFolder(PLUGIN_FOLDER);
  evRegisterPluginType(2);
  evRegisterParameterContainer("MovieContainer", "Movie Container", (char *)"");
  evRegisterParameterString("PausePointName", "Pause Point Name", "", 24, 32, "");
  evRegisterParameterInt("InitialDelayFrames", "Inital Delay (frames)", 0, -1800, 1800);
  evRegisterInfoText("info", PLUGIN_INFO);
  evRegisterTotalSize(12);
  return 0;
}

// ------------------------------------------------------------------ plugin entry points
// 0x100019d0 _PLUGIN_SAVE
PLUGINFUNC void PLUGIN_SAVE(void *pData)
{
    static_cast<CI2MovieClip*>(pData)->OnSave();
}

// 0x100019f0 _PLUGIN_GUI_STATUS
PLUGINFUNC void PLUGIN_GUI_STATUS(void *pData)
{
    static_cast<CI2MovieClip*>(pData)->OnUpdateUI();
}

// 0x10001a10 _PLUGIN_CHANGED_CALLBACK
PLUGINFUNC void PLUGIN_CHANGED_CALLBACK(void *pData, int iVarID)
{
    static_cast<CI2MovieClip*>(pData)->OnChanged(iVarID);
}

// 0x10001a30 _PLUGIN_EXEC_ACTION
PLUGINFUNC void PLUGIN_EXEC_ACTION(void *pData, int nID)
{
    static_cast<CI2MovieClip*>(pData)->OnCommand(nID);
}

// 0x10001a50 _PLUGIN_EXEC_PER_FIELD
PLUGINFUNC void PLUGIN_EXEC_PER_FIELD(void *pData)
{
    static_cast<CI2MovieClip*>(pData)->OnExecPerField();
}

// 0x10001a70 _PLUGIN_CLEANUP_FUNCTION
PLUGINFUNC void PLUGIN_CLEANUP_FUNCTION(void *pData)
{
    static_cast<CI2MovieClip*>(pData)->~CI2MovieClip();
}

// 0x10001a90 _PLUGIN_INIT_FUNCTION
PLUGINFUNC void PLUGIN_INIT_FUNCTION(void *pData)
{
    new (pData) CI2MovieClip;
}

// 0x10001ab0 _PLUGIN_INIT
PLUGINFUNC void PLUGIN_INIT()
{
    CI2MovieClip::Register();
}
