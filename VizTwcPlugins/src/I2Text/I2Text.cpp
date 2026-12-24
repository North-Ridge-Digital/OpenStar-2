// I2Text.cpp - reconstructed from I2Text.evp (TWC i2 7.0.0.19713, VC9) and its PDB.
// Original: d:\buildsrc\tags\7.0.0-release\viz-plugins\I2Text\I2Text.cpp (PDB source list).
// Every function carries its address in the original image; raw output: decomp_native/I2Text/.
#include "I2Text.h"
#include <new>

// 0x10003010
char const * const CI2Text::PLUGIN_NAME = "I2Text";

// 0x10003014
char const * const CI2Text::PLUGIN_FOLDER = "I2";

// 0x10003018
char const * const CI2Text::PLUGIN_INFO =
    "                                   I2Text\n"
    "\n"
    "Purpose:\n"
    "\tThe I2Text plugin is used to display dynamic text.\n"
    "\n"
    "\n"
    "Placement:\n"
    "\tThe I2Text plugin can be placed anywhere in the scene tree, as long \n"
    "\tas it is not the child of a DataObject plugin.\n"
    "\n"
    "\n"
    "Usage:\n"
    "\tOn the I2Text container make sure there is a DataObject and \n"
    "\tControlDPObject plugin.  The DataObject plugin should have the data \n"
    "\ttype set to 'LocalTextLabel' for displaying configurable static text,\n"
    "\tor 'LocalSystem' for displaying a configurable system data field, \n"
    "\t'LocalEvent' to rotate through a list of configurable text phrases \n"
    "\tor 'LocalBackgroundImage' for displaying a list of configurable background images\n"
    "\tor 'LocalAdDealerTag' for displaying a list of configurable dealer tag text phrases.\n"
    "\tThe ControlDPObject should be in Direct VALUES mode.\n"
    "\n"
    "\n"
    "Parameters:\n"
    "\tAllow Multi-Line: Set to on if the Text plugin and scene handle \n"
    "\tmultiple lines of text.\n"
    "\n"
    "\n"
    "Errors:\n"
    "\n"
    "\tmissing required DataObject plugin:\n"
    "\t\tThe DataObject plugin is missing.\n"
    "\n"
    "\tDataObject is not of type 'LocalTextLabel' or 'LocalSystem' or 'LocalEvent' or 'LocalBackgroundImage' or 'LocalAdDealerTag':\n"
    "\t\tThe DataObject type must be set to LocalTextLabel for displaying configurable static text.\n"
    "\t\tThe DataObject type must be set to LocalSystem for displaying a configurable system data field.\n"
    "\t\tThe DataObject type must be set to LocalEvent to rotate through a list of configurable text phrases.\n"
    "\t\tThe DataObject type must be set to LocalBackgroundImage to rotate through a list of configurable background images.\n"
    "\t\tThe DataObject type must be set to LocalAdDealerTag to rotate through a list of dealer tag text phrases.\n"
    "\n"
    "\tmissing required ControlDPObject plugin:\n"
    "\t\tThe ControlDPObject plugin is missing.\n";

// 0x100018b0 public: void __thiscall CI2Text::OnUpdateUI(void)
void CI2Text::OnUpdateUI()
{
}

// 0x100018c0 public: void __thiscall CI2Text::OnChanged(int)
void CI2Text::OnChanged(int iVarID)
{
}

// 0x100018d0 public: void __thiscall CI2Text::OnCommand(int)
void CI2Text::OnCommand(int nID)
{
}

// 0x100018e0 public: void __thiscall CI2Text::OnExecPerField(void)
void CI2Text::OnExecPerField()
{
}

// 0x100018f0 public: void __thiscall CI2Text::OnSave(void)
void CI2Text::OnSave()
{
}

// 0x10001900 public: __thiscall CI2Text::~CI2Text(void)
CI2Text::~CI2Text()
{
}

// 0x10001910 public: __thiscall CI2Text::CI2Text(void)
CI2Text::CI2Text()
{
}

// 0x10001920 public: static int __cdecl CI2Text::Register(void)
int CI2Text::Register()
{
  evRegisterPlugin(PLUGIN_NAME);
  evRegisterPluginFolder(PLUGIN_FOLDER);
  evRegisterPluginType(2);
  evRegisterParameterBool("AllowNewLine", "Allow Multi-Line", false);
  evRegisterInfoText("info", PLUGIN_INFO);
  evRegisterTotalSize(1);
  return 0;
}

// ------------------------------------------------------------------ plugin entry points
// 0x10001990 _PLUGIN_SAVE
PLUGINFUNC void PLUGIN_SAVE(void *pData)
{
    static_cast<CI2Text*>(pData)->OnSave();
}

// 0x100019b0 _PLUGIN_GUI_STATUS
PLUGINFUNC void PLUGIN_GUI_STATUS(void *pData)
{
    static_cast<CI2Text*>(pData)->OnUpdateUI();
}

// 0x100019d0 _PLUGIN_CHANGED_CALLBACK
PLUGINFUNC void PLUGIN_CHANGED_CALLBACK(void *pData, int iVarID)
{
    static_cast<CI2Text*>(pData)->OnChanged(iVarID);
}

// 0x100019f0 _PLUGIN_EXEC_ACTION
PLUGINFUNC void PLUGIN_EXEC_ACTION(void *pData, int nID)
{
    static_cast<CI2Text*>(pData)->OnCommand(nID);
}

// 0x10001a10 _PLUGIN_EXEC_PER_FIELD
PLUGINFUNC void PLUGIN_EXEC_PER_FIELD(void *pData)
{
    static_cast<CI2Text*>(pData)->OnExecPerField();
}

// 0x10001a30 _PLUGIN_CLEANUP_FUNCTION
PLUGINFUNC void PLUGIN_CLEANUP_FUNCTION(void *pData)
{
    static_cast<CI2Text*>(pData)->~CI2Text();
}

// 0x10001a50 _PLUGIN_INIT_FUNCTION
PLUGINFUNC void PLUGIN_INIT_FUNCTION(void *pData)
{
    new (pData) CI2Text;
}

// 0x10001a70 _PLUGIN_INIT
PLUGINFUNC void PLUGIN_INIT()
{
    CI2Text::Register();
}
