// I2DataPoint.cpp - reconstructed from I2DataPoint.evp (TWC i2 7.0.0.19713, VC9) and its PDB.
// Original: d:\buildsrc\tags\7.0.0-release\viz-plugins\I2DataPoint\I2DataPoint.cpp (PDB source list).
// Every function carries its address in the original image; raw output: decomp_native/I2DataPoint/.
#include "I2DataPoint.h"
#include <new>

// 0x10003010
char const * const CI2DataPoint::PLUGIN_NAME = "I2DataPoint";

// 0x10003014
char const * const CI2DataPoint::PLUGIN_FOLDER = "I2";

// 0x10003018
char const * const CI2DataPoint::PLUGIN_INFO =
    "                                 I2DataPoint\n"
    "\n"
    "Purpose:\n"
    "\tThe I2DataPoint plugin is used to display a single time period of data\n"
    "\tfor a geographic location.\n"
    "\n"
    "\n"
    "Placement:\n"
    "\tThe I2DataPoint plugin can be placed anywhere in the scene tree, as\n"
    "\tlong as it is not the child of a DataObject plugin.\n"
    "\n"
    "\n"
    "Usage:\n"
    "\tOn the I2DataPoint container make sure there are DataObject and \n"
    "\tControlDPObject plugins.  The DataObject plugin should have the data\n"
    "\ttype set and the ControlDPObject should be in Direct VALUES mode.\n"
    "\n"
    "\n"
    "Parameters:\n"
    "\tPart of a Sequence: Should be on if this data point part of a sequence\n"
    "\tof related data points for the same location with different (fixed \n"
    "\toffset) time periods\n"
    "\t\n"
    "\tSequence Group: If 'Part of a Sequence' is on this will be the a \n"
    "\tunique number for the sequence.\n"
    "\t\n"
    "\tSequence Number: If 'Part of a Sequence' is on this will be which \n"
    "\toffset this data point is, in relation to the other points.  The first\n"
    "\tpoint is number 1.\n"
    "\t\n"
    "\n"
    "Errors:\n"
    "\n"
    "\tmissing required DataObject plugin:\n"
    "\t\tThe DataObject plugin is missing.\n"
    "\t\t\n"
    "\t\n"
    "\tmissing required ControlDPObject plugin:\n"
    "\t\tThe ControlDPObject plugin is missing.\n"
    "            \n"
    "\tshould not be a weather point:\n"
    "\t\tThe WPoint plugin should not be used or The DataObject data \n"
    "\t\ttype should not be WeatherPoint.\n"
    "\t\t\n"
    "\tcan not use an Audio dataType without using a corresponding I2Audio plugin:\n"
    "\t\tIf the DataObject data type ends with 'Audio' an I2Audio \n"
    "\t\tplugin must be used to playback the audio; or a non 'Audio'\n"
    "\t\tdata type should be used.\n"
    "\t\t\n"
    "\t\n"
    "\tdataType doesn't match Sequence Group dataType:\n"
    "\t\tAll DataObjects in the sequence must have the same data type.\n"
    "\t\t\n"
    "\tSequence Number already in use in Sequence Group:\n"
    "\t\tEach data point must have a unique sequence number within the\n"
    "\t\tSequence Group.\n";

// 0x100018b0 public: void __thiscall CI2DataPoint::OnUpdateUI(void)
void CI2DataPoint::OnUpdateUI()
{
  evSendGuiParameterShow("SequenceGroup", this->useSequence);
  evSendGuiParameterShow("SequenceNum", this->useSequence);
}

// 0x10001900 public: void __thiscall CI2DataPoint::OnChanged(int)
void CI2DataPoint::OnChanged(int iVarID)
{
}

// 0x10001910 public: void __thiscall CI2DataPoint::OnCommand(int)
void CI2DataPoint::OnCommand(int nID)
{
}

// 0x10001920 public: void __thiscall CI2DataPoint::OnExecPerField(void)
void CI2DataPoint::OnExecPerField()
{
}

// 0x10001930 public: void __thiscall CI2DataPoint::OnSave(void)
void CI2DataPoint::OnSave()
{
}

// 0x10001940 public: __thiscall CI2DataPoint::~CI2DataPoint(void)
CI2DataPoint::~CI2DataPoint()
{
}

// 0x10001950 public: __thiscall CI2DataPoint::CI2DataPoint(void)
CI2DataPoint::CI2DataPoint()
{
}

// 0x10001960 public: static int __cdecl CI2DataPoint::Register(void)
int CI2DataPoint::Register()
{
  evRegisterPlugin(PLUGIN_NAME);
  evRegisterPluginFolder(PLUGIN_FOLDER);
  evRegisterPluginType(2);
  evRegisterParameterBool("UseSequence", "Part of a Sequence", false);
  evRegisterParameterInt("SequenceGroup", "Sequence Group", 1, 1, 2048);
  evRegisterParameterInt("SequenceNum", "Sequence Number", 1, 1, 2048);
  evRegisterInfoText("info", PLUGIN_INFO);
  evRegisterTotalSize(12);
  return 0;
}

// ------------------------------------------------------------------ plugin entry points
// 0x10001a00 _PLUGIN_SAVE
PLUGINFUNC void PLUGIN_SAVE(void *pData)
{
    static_cast<CI2DataPoint*>(pData)->OnSave();
}

// 0x10001a20 _PLUGIN_GUI_STATUS
PLUGINFUNC void PLUGIN_GUI_STATUS(void *pData)
{
    static_cast<CI2DataPoint*>(pData)->OnUpdateUI();
}

// 0x10001a40 _PLUGIN_CHANGED_CALLBACK
PLUGINFUNC void PLUGIN_CHANGED_CALLBACK(void *pData, int iVarID)
{
    static_cast<CI2DataPoint*>(pData)->OnChanged(iVarID);
}

// 0x10001a60 _PLUGIN_EXEC_ACTION
PLUGINFUNC void PLUGIN_EXEC_ACTION(void *pData, int nID)
{
    static_cast<CI2DataPoint*>(pData)->OnCommand(nID);
}

// 0x10001a80 _PLUGIN_EXEC_PER_FIELD
PLUGINFUNC void PLUGIN_EXEC_PER_FIELD(void *pData)
{
    static_cast<CI2DataPoint*>(pData)->OnExecPerField();
}

// 0x10001aa0 _PLUGIN_CLEANUP_FUNCTION
PLUGINFUNC void PLUGIN_CLEANUP_FUNCTION(void *pData)
{
    static_cast<CI2DataPoint*>(pData)->~CI2DataPoint();
}

// 0x10001ac0 _PLUGIN_INIT_FUNCTION
PLUGINFUNC void PLUGIN_INIT_FUNCTION(void *pData)
{
    new (pData) CI2DataPoint;
}

// 0x10001ae0 _PLUGIN_INIT
PLUGINFUNC void PLUGIN_INIT()
{
    CI2DataPoint::Register();
}
