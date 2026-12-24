// I2Image.cpp - reconstructed from I2Image.evp (TWC i2 7.0.0.19713, VC9) and its PDB.
// Original: d:\buildsrc\tags\7.0.0-release\viz-plugins\I2Image\I2Image.cpp (PDB source list).
// Every function carries its address in the original image; raw output: decomp_native/I2Image/.
#include "I2Image.h"
#include <new>

// 0x10003010
char const * const CI2Image::PLUGIN_NAME = "I2Image";

// 0x10003014
char const * const CI2Image::PLUGIN_FOLDER = "I2";

// 0x10003018
char const * const CI2Image::PLUGIN_INFO =
    "                                   I2Image\n"
    "\n"
    "Purpose:\n"
    "\tThe I2Image plugin is used to display an image or 3d geometry in a \n"
    "\tscene from a specified directory.\n"
    "\n"
    "\n"
    "Placement:\n"
    "\tThe I2Image plugin can be placed anywhere in the scene tree, as long \n"
    "\tas it is not the child of a DataObject plugin.\n"
    "\n"
    "\n"
    "Usage:\n"
    "\tOn the I2Image container make sure there is a DataObject and \n"
    "\tControlDPObject plugin.  The DataObject plugin should have the data \n"
    "\ttype set to 'LocalImage' and the ControlDPObject should be in\n"
    "\tDirect VALUES mode.  There should be either a DataImage or a \n"
    "\tData3DObject plugin beneath the I2Image.  The prefix of the DateImage \n"
    "\tor Data3DObject plugin should point to a directory including the \n"
    "\ttrailing slash.\n"
    "\n"
    "\n"
    "Parameters:\n"
    "\tNone.\n"
    "\n"
    "\n"
    "Errors:\n"
    "\n"
    "\tmissing required DataObject plugin:\n"
    "\t\tThe DataObject plugin is missing.\n"
    "\n"
    "\tDataObject is not of type 'LocalImage':\n"
    "\t\tThe DataObject type must be set to LocalImage.\n"
    "\n"
    "\tmissing required ControlDPObject plugin:\n"
    "\t\tThe ControlDPObject plugin is missing.\n"
    "\n"
    "\tDataImage or Data3DObject prefix '' does not end with '/':\n"
    "\t\tThe DataImage prefix should point to a directory including the trailing slash.\n"
    "\n"
    "\tDataImage or Data3DObject plugins was not found on any child containers:\n"
    "\t\tThere should be one DataImage plugin on a child container of \n"
    "\t\tthe I2Image.\n";

// 0x100018b0 public: void __thiscall CI2Image::OnUpdateUI(void)
void CI2Image::OnUpdateUI()
{
}

// 0x100018c0 public: void __thiscall CI2Image::OnChanged(int)
void CI2Image::OnChanged(int iVarID)
{
}

// 0x100018d0 public: void __thiscall CI2Image::OnCommand(int)
void CI2Image::OnCommand(int nID)
{
}

// 0x100018e0 public: void __thiscall CI2Image::OnExecPerField(void)
void CI2Image::OnExecPerField()
{
}

// 0x100018f0 public: void __thiscall CI2Image::OnSave(void)
void CI2Image::OnSave()
{
}

// 0x10001900 public: __thiscall CI2Image::~CI2Image(void)
CI2Image::~CI2Image()
{
}

// 0x10001910 public: __thiscall CI2Image::CI2Image(void)
CI2Image::CI2Image()
{
}

// 0x10001920 public: static int __cdecl CI2Image::Register(void)
int CI2Image::Register()
{
  evRegisterPlugin(PLUGIN_NAME);
  evRegisterPluginFolder(PLUGIN_FOLDER);
  evRegisterPluginType(2);
  evRegisterInfoText("info", PLUGIN_INFO);
  evRegisterTotalSize(1);
  return 0;
}

// ------------------------------------------------------------------ plugin entry points
// 0x10001980 _PLUGIN_SAVE
PLUGINFUNC void PLUGIN_SAVE(void *pData)
{
    static_cast<CI2Image*>(pData)->OnSave();
}

// 0x100019a0 _PLUGIN_GUI_STATUS
PLUGINFUNC void PLUGIN_GUI_STATUS(void *pData)
{
    static_cast<CI2Image*>(pData)->OnUpdateUI();
}

// 0x100019c0 _PLUGIN_CHANGED_CALLBACK
PLUGINFUNC void PLUGIN_CHANGED_CALLBACK(void *pData, int iVarID)
{
    static_cast<CI2Image*>(pData)->OnChanged(iVarID);
}

// 0x100019e0 _PLUGIN_EXEC_ACTION
PLUGINFUNC void PLUGIN_EXEC_ACTION(void *pData, int nID)
{
    static_cast<CI2Image*>(pData)->OnCommand(nID);
}

// 0x10001a00 _PLUGIN_EXEC_PER_FIELD
PLUGINFUNC void PLUGIN_EXEC_PER_FIELD(void *pData)
{
    static_cast<CI2Image*>(pData)->OnExecPerField();
}

// 0x10001a20 _PLUGIN_CLEANUP_FUNCTION
PLUGINFUNC void PLUGIN_CLEANUP_FUNCTION(void *pData)
{
    static_cast<CI2Image*>(pData)->~CI2Image();
}

// 0x10001a40 _PLUGIN_INIT_FUNCTION
PLUGINFUNC void PLUGIN_INIT_FUNCTION(void *pData)
{
    new (pData) CI2Image;
}

// 0x10001a60 _PLUGIN_INIT
PLUGINFUNC void PLUGIN_INIT()
{
    CI2Image::Register();
}
