// I2PausePointController.cpp - reconstructed from I2PausePointController.evp (TWC i2 7.0.0.19713, VC9) and its PDB.
// Original: d:\buildsrc\tags\7.0.0-release\viz-plugins\I2PausePointController\I2PausePointController.cpp (PDB source list).
// Every function carries its address in the original image; raw output: decomp_native/I2PausePointController/.
#include "I2PausePointController.h"
#include <new>

// 0x10003010
char const * const CI2PausePointController::PLUGIN_NAME = "I2PausePointController";

// 0x10003014
char const * const CI2PausePointController::PLUGIN_FOLDER = "I2";

// 0x10003018
char const * const CI2PausePointController::PLUGIN_INFO =
    "                                   I2PausePointController\n"
    "\n"
    "Purpose:\n"
    "\tThe I2PausePointController plugin is used to dynamicically control the number of pause points included in the scene.\n"
    "   In addtion, the overall duration of the scene is adjusted based on the actual number of pause points included \n"
    "   and an optional offset that can be specified in this plugin.\n"
    "\n"
    "\n"
    "Placement:\n"
    "\tThe I2PausePointController plugin can be placed anywhere in the scene tree, as long \n"
    "\tas it is not the child of a DataObject plugin.\n"
    "\n"
    "\n"
    "Usage:\n"
    "\tOn the I2PausePointController container make sure there is a DataObject and \n"
    "\tControlDPObject plugin.  The DataObject plugin should be of any data \n"
    "\ttype such that it contains a field (or has a value pushed into that field) that is \n"
    "   set to the dynamic number of pause points,\n"
    "\tThe ControlDPObject should be in Direct VALUES mode.\n"
    "\n"
    "\n"
    "Parameters:\n"
    "\tDirector Name: the name of the director whose pause points you want to control. \n"
    "\tThe 'Default' director is normally used, but another value can be typed in to control \n"
    "\tanother director if desired. \n"
    "\n"
    "\tField Name: the name of the field that contains the number of pause points you want to display. \n"
    "\n"
    "\tTotal Duration Offset: The number of frames you want to add (positive number) or subtract (negative number) \n"
    "\tto the total duration of the scene (in frames). It defaults to zero, meaning that the scene duration will \n"
    "\tbe adjusted to be that up to that last pause point included, plus/minus the offset if specified. \n"
    "\n"
    "\n"
    "Errors:\n"
    "\n"
    "\tmissing required DataObject plugin:\n"
    "\t\tThe DataObject plugin is missing.\n"
    "\n"
    "\tField Name is empty:\n"
    "\t\tThe field name (containing the number of pause points to include) is missing.\n"
    "\n"
    "\tDirector Name is empty:\n"
    "\t\tThe director name is missing. One must be specified, usually 'Default'\n";

// 0x100018b0 public: void __thiscall CI2PausePointController::OnUpdateUI(void)
void CI2PausePointController::OnUpdateUI()
{
  evSendGuiParameterShow("TotalDurationOffset", this->Advanced);
}

// 0x100018e0 public: void __thiscall CI2PausePointController::OnChanged(int)
void CI2PausePointController::OnChanged(int iVarID)
{
}

// 0x100018f0 public: void __thiscall CI2PausePointController::OnCommand(int)
void CI2PausePointController::OnCommand(int nID)
{
}

// 0x10001900 public: void __thiscall CI2PausePointController::OnExecPerField(void)
void CI2PausePointController::OnExecPerField()
{
}

// 0x10001910 public: void __thiscall CI2PausePointController::OnSave(void)
void CI2PausePointController::OnSave()
{
}

// 0x10001920 public: __thiscall CI2PausePointController::~CI2PausePointController(void)
CI2PausePointController::~CI2PausePointController()
{
}

// 0x10001930 public: __thiscall CI2PausePointController::CI2PausePointController(void)
CI2PausePointController::CI2PausePointController()
{
}

// 0x10001940 public: static int __cdecl CI2PausePointController::Register(void)
int CI2PausePointController::Register()
{
  evRegisterPlugin(PLUGIN_NAME);
  evRegisterPluginFolder(PLUGIN_FOLDER);
  evRegisterPluginType(2);
  evRegisterParameterString("Name", "Director Name", "Default", 32, 128, "");
  evRegisterParameterString("FieldName", "Field Name", "", 32, 128, "");
  evRegisterParameterBool("Advanced", "Advanced Options", false);
  evRegisterParameterInt("TotalDurationOffset", "Total Duration Offset", 0, -2048, 2048);
  evRegisterInfoText("info", PLUGIN_INFO);
  evRegisterTotalSize(16);
  return 0;
}

// ------------------------------------------------------------------ plugin entry points
// 0x10001a10 _PLUGIN_SAVE
PLUGINFUNC void PLUGIN_SAVE(void *pData)
{
    static_cast<CI2PausePointController*>(pData)->OnSave();
}

// 0x10001a30 _PLUGIN_GUI_STATUS
PLUGINFUNC void PLUGIN_GUI_STATUS(void *pData)
{
    static_cast<CI2PausePointController*>(pData)->OnUpdateUI();
}

// 0x10001a50 _PLUGIN_CHANGED_CALLBACK
PLUGINFUNC void PLUGIN_CHANGED_CALLBACK(void *pData, int iVarID)
{
    static_cast<CI2PausePointController*>(pData)->OnChanged(iVarID);
}

// 0x10001a70 _PLUGIN_EXEC_ACTION
PLUGINFUNC void PLUGIN_EXEC_ACTION(void *pData, int nID)
{
    static_cast<CI2PausePointController*>(pData)->OnCommand(nID);
}

// 0x10001a90 _PLUGIN_EXEC_PER_FIELD
PLUGINFUNC void PLUGIN_EXEC_PER_FIELD(void *pData)
{
    static_cast<CI2PausePointController*>(pData)->OnExecPerField();
}

// 0x10001ab0 _PLUGIN_CLEANUP_FUNCTION
PLUGINFUNC void PLUGIN_CLEANUP_FUNCTION(void *pData)
{
    static_cast<CI2PausePointController*>(pData)->~CI2PausePointController();
}

// 0x10001ad0 _PLUGIN_INIT_FUNCTION
PLUGINFUNC void PLUGIN_INIT_FUNCTION(void *pData)
{
    new (pData) CI2PausePointController;
}

// 0x10001af0 _PLUGIN_INIT
PLUGINFUNC void PLUGIN_INIT()
{
    CI2PausePointController::Register();
}
