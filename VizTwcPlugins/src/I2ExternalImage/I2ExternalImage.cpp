// I2ExternalImage.cpp - reconstructed from I2ExternalImage.evp (TWC i2 7.0.0.19713, VC9) and its PDB.
// Original: d:\buildsrc\tags\7.0.0-release\viz-plugins\I2ExternalImage\I2ExternalImage.cpp (PDB source list).
// Every function carries its address in the original image; raw output: decomp_native/I2ExternalImage/.
#include "I2ExternalImage.h"
#include <new>

// 0x10003010
char const * const CI2ExternalImage::PLUGIN_NAME = "I2ExternalImage";

// 0x10003014
char const * const CI2ExternalImage::PLUGIN_FOLDER = "I2";

// 0x10003018
char const * const CI2ExternalImage::PLUGIN_INFO =
    "                               I2ExternalImage\n"
    "\n"
    "Purpose:\n"
    "\tThe I2ExternalImage plugin is used to display an external image in a \n"
    "\tscene.  An external image is a jpeg, png or tiff image not imported\n"
    "\tinto the viz tree and managed externally.\n"
    "\n"
    "\n"
    "Placement:\n"
    "\tThe I2ExternalImage plugin can be placed anywhere in the scene tree, \n"
    "\tas long as it is not the child of a DataObject plugin.\n"
    "\n"
    "\n"
    "Usage:\n"
    "\tOn the I2ExternalImage container make sure there is a DataObject and \n"
    "\tControlDPObject plugin.  The DataObject plugin should have the data \n"
    "\ttype set to 'LocalExternalImage' and the ControlDPObject should be in\n"
    "\tDirect VALUES mode.  There should be one and only one DataImage plugin\n"
    "\tbeneath the I2ExternalImage.  The prefix of the DateImage should be \n"
    "\tempty.\n"
    "\n"
    "\n"
    "Parameters:\n"
    "\tMax Width: The maximum width of the image that can be configured (in\n"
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
    "\tDataObject is not of type 'LocalExternalImage':\n"
    "\t\tThe DataObject type must be set to LocalExternalImage.\n"
    "\n"
    "\tmissing required ControlDPObject plugin:\n"
    "\t\tThe ControlDPObject plugin is missing.\n"
    "\n"
    "\tDataImage prefix should be empty:\n"
    "\t\tThe DataImage prefix should be empty\n"
    "\n"
    "\tDataImage plugin was not found on any child containers:\n"
    "\t\tThere should be one DataImage plugin on a child container of \n"
    "\t\tthe I2ExternalImage.\n";

// 0x100018b0 public: void __thiscall CI2ExternalImage::OnUpdateUI(void)
void CI2ExternalImage::OnUpdateUI()
{
}

// 0x100018c0 public: void __thiscall CI2ExternalImage::OnChanged(int)
void CI2ExternalImage::OnChanged(int iVarID)
{
}

// 0x100018d0 public: void __thiscall CI2ExternalImage::OnCommand(int)
void CI2ExternalImage::OnCommand(int nID)
{
}

// 0x100018e0 public: void __thiscall CI2ExternalImage::OnExecPerField(void)
void CI2ExternalImage::OnExecPerField()
{
}

// 0x100018f0 public: void __thiscall CI2ExternalImage::OnSave(void)
void CI2ExternalImage::OnSave()
{
}

// 0x10001900 public: __thiscall CI2ExternalImage::~CI2ExternalImage(void)
CI2ExternalImage::~CI2ExternalImage()
{
}

// 0x10001910 public: __thiscall CI2ExternalImage::CI2ExternalImage(void)
CI2ExternalImage::CI2ExternalImage()
{
}

// 0x10001920 public: static int __cdecl CI2ExternalImage::Register(void)
int CI2ExternalImage::Register()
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
    static_cast<CI2ExternalImage*>(pData)->OnSave();
}

// 0x10001a10 _PLUGIN_GUI_STATUS
PLUGINFUNC void PLUGIN_GUI_STATUS(void *pData)
{
    static_cast<CI2ExternalImage*>(pData)->OnUpdateUI();
}

// 0x10001a30 _PLUGIN_CHANGED_CALLBACK
PLUGINFUNC void PLUGIN_CHANGED_CALLBACK(void *pData, int iVarID)
{
    static_cast<CI2ExternalImage*>(pData)->OnChanged(iVarID);
}

// 0x10001a50 _PLUGIN_EXEC_ACTION
PLUGINFUNC void PLUGIN_EXEC_ACTION(void *pData, int nID)
{
    static_cast<CI2ExternalImage*>(pData)->OnCommand(nID);
}

// 0x10001a70 _PLUGIN_EXEC_PER_FIELD
PLUGINFUNC void PLUGIN_EXEC_PER_FIELD(void *pData)
{
    static_cast<CI2ExternalImage*>(pData)->OnExecPerField();
}

// 0x10001a90 _PLUGIN_CLEANUP_FUNCTION
PLUGINFUNC void PLUGIN_CLEANUP_FUNCTION(void *pData)
{
    static_cast<CI2ExternalImage*>(pData)->~CI2ExternalImage();
}

// 0x10001ab0 _PLUGIN_INIT_FUNCTION
PLUGINFUNC void PLUGIN_INIT_FUNCTION(void *pData)
{
    new (pData) CI2ExternalImage;
}

// 0x10001ad0 _PLUGIN_INIT
PLUGINFUNC void PLUGIN_INIT()
{
    CI2ExternalImage::Register();
}
