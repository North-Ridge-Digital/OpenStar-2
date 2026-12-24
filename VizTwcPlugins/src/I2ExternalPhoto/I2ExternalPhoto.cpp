// I2ExternalPhoto.cpp - reconstructed from I2ExternalPhoto.evp (TWC i2 7.0.0.19713, VC9) and its PDB.
// Original: d:\buildsrc\tags\7.0.0-release\viz-plugins\I2ExternalPhoto\I2ExternalPhoto.cpp (PDB source list).
// Every function carries its address in the original image; raw output: decomp_native/I2ExternalPhoto/.
#include "I2ExternalPhoto.h"
#include <new>

// 0x10003010
char const * const CI2ExternalPhoto::PLUGIN_NAME = "I2ExternalPhoto";

// 0x10003014
char const * const CI2ExternalPhoto::PLUGIN_FOLDER = "I2";

// 0x10003018
char const * const CI2ExternalPhoto::PLUGIN_INFO =
    "\t\t\t       I2ExternalPhoto\n"
    "\n"
    "Purpose:\n"
    "\tThe I2ExternalPhoto plugin is used to display an external image along\n"
    "\twith a title and caption.  An external image is a jpeg, png or tiff \n"
    "\timage not imported into the viz tree and managed externally.\n"
    "\n"
    "\n"
    "Placement:\n"
    "\tThe I2ExternalPhoto plugin can be placed anywhere in the scene tree, \n"
    "\tas long as it is not the child of a DataObject plugin.\n"
    "\n"
    "\n"
    "Usage:\n"
    "\tOn the I2ExternalPhoto container make sure there is a DataObject and \n"
    "\tControlDPObject plugin.  The DataObject plugin should have the data \n"
    "\ttype set to 'LocalExternalPhoto' and the ControlDPObject should be in\n"
    "\tDirect VALUES mode.  There should be one and only one DataImage plugin \n"
    "\tbeneath the I2ExternalPhoto.  The prefix of the DateImage should be \n"
    "\tempty.\n"
    "\n"
    "\n"
    "Parameters:\n"
    "\tMax Width: The maximum width of the image that can be configured (in \n"
    "\tpixels).\n"
    "\tMax Height: The maximum height of the image that can be configured (in\n"
    "\tpixels).\n"
    "\tMin Width: The minimum width of the image that can be configured (in\n"
    "\tpixels).\n"
    "\tMin Height: The minimum height of the image that can be configured (in\n"
    "\tpixels).\n"
    "\t\n"
    "\n"
    "Errors:\n"
    "\n"
    "\tmissing required DataObject plugin:\n"
    "\t\tThe DataObject plugin is missing.\n"
    "\n"
    "\tDataObject is not of type 'LocalExternalPhoto':\n"
    "\t\tThe DataObject type must be set to LocalExternalPhoto.\n"
    "\n"
    "\tmissing required ControlDPObject plugin:\n"
    "\t\tThe ControlDPObject plugin is missing.\n"
    "\n"
    "\tDataImage prefix should be empty:\n"
    "\t\tThe DataImage prefix should be empty\n"
    "\n"
    "\tDataImage plugin was not found on any child containers:\n"
    "\t\tThere should be one DataImage plugin on a child container of \n"
    "\t\tthe I2ExternalPhoto.\n";

// 0x100018b0 public: void __thiscall CI2ExternalPhoto::OnUpdateUI(void)
void CI2ExternalPhoto::OnUpdateUI()
{
}

// 0x100018c0 public: void __thiscall CI2ExternalPhoto::OnChanged(int)
void CI2ExternalPhoto::OnChanged(int iVarID)
{
}

// 0x100018d0 public: void __thiscall CI2ExternalPhoto::OnCommand(int)
void CI2ExternalPhoto::OnCommand(int nID)
{
}

// 0x100018e0 public: void __thiscall CI2ExternalPhoto::OnExecPerField(void)
void CI2ExternalPhoto::OnExecPerField()
{
}

// 0x100018f0 public: void __thiscall CI2ExternalPhoto::OnSave(void)
void CI2ExternalPhoto::OnSave()
{
}

// 0x10001900 public: __thiscall CI2ExternalPhoto::~CI2ExternalPhoto(void)
CI2ExternalPhoto::~CI2ExternalPhoto()
{
}

// 0x10001910 public: __thiscall CI2ExternalPhoto::CI2ExternalPhoto(void)
CI2ExternalPhoto::CI2ExternalPhoto()
{
}

// 0x10001920 public: static int __cdecl CI2ExternalPhoto::Register(void)
int CI2ExternalPhoto::Register()
{
  evRegisterPlugin(PLUGIN_NAME);
  evRegisterPluginFolder(PLUGIN_FOLDER);
  evRegisterPluginType(2);
  evRegisterParameterInt("MaxWidth", "Max Width", 0, 0, 2048);
  evRegisterParameterInt("MaxHeight", "Max Height", 0, 0, 2048);
  evRegisterParameterInt("MinWidth", "Min Width", 0, 0, 2048);
  evRegisterParameterInt("MinHeight", "Min Height", 0, 0, 2048);
  evRegisterInfoText("info", PLUGIN_INFO);
  evRegisterTotalSize(16);
  return 0;
}

// ------------------------------------------------------------------ plugin entry points
// 0x100019f0 _PLUGIN_SAVE
PLUGINFUNC void PLUGIN_SAVE(void *pData)
{
    static_cast<CI2ExternalPhoto*>(pData)->OnSave();
}

// 0x10001a10 _PLUGIN_GUI_STATUS
PLUGINFUNC void PLUGIN_GUI_STATUS(void *pData)
{
    static_cast<CI2ExternalPhoto*>(pData)->OnUpdateUI();
}

// 0x10001a30 _PLUGIN_CHANGED_CALLBACK
PLUGINFUNC void PLUGIN_CHANGED_CALLBACK(void *pData, int iVarID)
{
    static_cast<CI2ExternalPhoto*>(pData)->OnChanged(iVarID);
}

// 0x10001a50 _PLUGIN_EXEC_ACTION
PLUGINFUNC void PLUGIN_EXEC_ACTION(void *pData, int nID)
{
    static_cast<CI2ExternalPhoto*>(pData)->OnCommand(nID);
}

// 0x10001a70 _PLUGIN_EXEC_PER_FIELD
PLUGINFUNC void PLUGIN_EXEC_PER_FIELD(void *pData)
{
    static_cast<CI2ExternalPhoto*>(pData)->OnExecPerField();
}

// 0x10001a90 _PLUGIN_CLEANUP_FUNCTION
PLUGINFUNC void PLUGIN_CLEANUP_FUNCTION(void *pData)
{
    static_cast<CI2ExternalPhoto*>(pData)->~CI2ExternalPhoto();
}

// 0x10001ab0 _PLUGIN_INIT_FUNCTION
PLUGINFUNC void PLUGIN_INIT_FUNCTION(void *pData)
{
    new (pData) CI2ExternalPhoto;
}

// 0x10001ad0 _PLUGIN_INIT
PLUGINFUNC void PLUGIN_INIT()
{
    CI2ExternalPhoto::Register();
}
