// I2PlaylistScroller.cpp - reconstructed from I2PlaylistScroller.evp (TWC i2 7.0.0.19713, VC9) and its PDB.
// Original: d:\buildsrc\tags\7.0.0-release\viz-plugins\I2PlaylistScroller\I2PlaylistScroller.cpp (PDB source list).
// Every function carries its address in the original image; raw output: decomp_native/I2PlaylistScroller/.
#include "I2PlaylistScroller.h"
#include <new>

// 0x10004010
char const * const CI2PlaylistScroller::PLUGIN_NAME = "I2PlaylistScroller";

// 0x10004014
char const * const CI2PlaylistScroller::PLUGIN_FOLDER = "I2";

// 0x10004018
char const * const CI2PlaylistScroller::PLUGIN_INFO =
    "                                   I2PlaylistScroller\n"
    "\n"
    "Purpose:\n"
    "\tThe I2PlaylistScroller plugin is used to play back an animation that is\n"
    "\tlinked to a playlist at run-time.\n"
    "\n"
    "\n"
    "Placement:\n"
    "\tThe I2PlaylistScroller plugin can be placed anywhere in the scene tree.\n"
    "\n"
    "\n"
    "Usage:\n"
    "\t\n"
    "\n"
    "\n"
    "Parameters:\n"
    "\tInitial Delay: If this value is not zero, the scroller will be\n"
    "   hidden at the beginning of the scene while the specified number\n"
    "   of products are played. This can be fine-tuned with Delay Offset.\n"
    "\n"
    "\tDelay Offset: The period (in seconds) for which the scroller will\n"
    "   be hidden at the start of the scene.  If Initial Delay is not zero\n"
    "   this period is added to the duration of the products specified by\n"
    "   InitialDelay; in this case Delay Offset can be negative.\n"
    "\n"
    "\tLead Out Delay: If this value is not zero, the scroller will be\n"
    "   hidden at the end of the scene while the specified number of\n"
    "   products are played.  This can be fine-tuned with Lead Out Delay\n"
    "   Offset.\n"
    "\n"
    "\tLead Out Delay Offset: The period (in seconds) for which the scroller\n"
    "   will be hidden at the end of the scene.  If Lead Out Delay is not\n"
    "   zero, this period is added to the duration of the products that\n"
    "   Lead Out Delay specifies; in this case Lead Out Delay Offset can be \n"
    "   negative.\n"
    "\n"
    "\tDelay Visibility Frames: No longer used\n"
    "\n"
    "   Initial Transition Frames: The number of frames needed to show the\n"
    "   transition of the scroller onto the screen.\n"
    "\n"
    "   Final Truncated Frames: A number of frames to be lopped off the\n"
    "   end of the scroller's duration.  This is only applied if the Lead\n"
    "   Out Delay and/or Lead Out Delay Offset value is not zero.\n"
    "\n";

// 0x100018b0 public: void __thiscall CI2PlaylistScroller::OnUpdateUI(void)
void CI2PlaylistScroller::OnUpdateUI()
{
  evSendGuiParameterShow("InitialDelay", this->Advanced);
  evSendGuiParameterShow("DelayOffset", this->Advanced);
  evSendGuiParameterShow("LeadOutDelay", this->Advanced);
  evSendGuiParameterShow("LeadOutDelayOffset", this->Advanced);
  evSendGuiParameterShow("DelayVisibilityFrames", this->Advanced);
  evSendGuiParameterShow("InitialTransitionFrames", this->Advanced);
  evSendGuiParameterShow("FinalTruncatedFrames", this->Advanced);
  evSendGuiParameterShow("RepeatedItemCount", this->Advanced);
}

// 0x100019c0 public: void __thiscall CI2PlaylistScroller::OnChanged(int)
void CI2PlaylistScroller::OnChanged(int iVarID)
{
}

// 0x100019d0 public: void __thiscall CI2PlaylistScroller::OnCommand(int)
void CI2PlaylistScroller::OnCommand(int nID)
{
}

// 0x100019e0 public: void __thiscall CI2PlaylistScroller::OnExecPerField(void)
void CI2PlaylistScroller::OnExecPerField()
{
}

// 0x100019f0 public: void __thiscall CI2PlaylistScroller::OnSave(void)
void CI2PlaylistScroller::OnSave()
{
}

// 0x10001a00 public: __thiscall CI2PlaylistScroller::~CI2PlaylistScroller(void)
CI2PlaylistScroller::~CI2PlaylistScroller()
{
}

// 0x10001a10 public: __thiscall CI2PlaylistScroller::CI2PlaylistScroller(void)
CI2PlaylistScroller::CI2PlaylistScroller()
{
}

// 0x10001a20 public: static int __cdecl CI2PlaylistScroller::Register(void)
int CI2PlaylistScroller::Register()
{
  const char *scrollType[4];

  evRegisterPlugin(PLUGIN_NAME);
  evRegisterPluginFolder(PLUGIN_FOLDER);
  evRegisterPluginType(2);
  evRegisterParameterString("DirectorName", "Director Name", "", 24, 32, "");
  evRegisterParameterFloat("PlayOffset", "Play Offset (seconds)", 0.0, -60.0, 60.0);
  scrollType[0] = "Text";
  scrollType[1] = "Image";
  scrollType[2] = "Progress Bar";
  scrollType[3] = NULL;
  evRegisterParameterRadio("Type", "ScrollerType", 0, scrollType);
  evRegisterParameterBool("Advanced", "Advanced Options", false);
  evRegisterParameterInt("InitialDelay", "Inital Delay (Number of Products to Skip)", 0, 0, 25);
  evRegisterParameterFloat("DelayOffset", "Delay Offset (seconds)", 0.0, -60.0, 60.0);
  evRegisterParameterInt("LeadOutDelay", "Lead Out Delay (Number of products to hide the scroller at the end)", 0, 0, 25);
  evRegisterParameterFloat("LeadOutDelayOffset", "Lead Out Delay Offset (Number of seconds to hide the scroller at the end)", 0.0, -60.0, 60.0);
  evRegisterParameterInt("DelayVisibilityFrames", "Delay Visibility Frames (No longer used)", 12, -300, 300);
  evRegisterParameterInt("InitialTransitionFrames", "Initial Transition Frames (Number of frames needed for the scroller to transition onto the screen)", 7, -300, 300);
  evRegisterParameterInt("FinalTruncatedFrames", "Final Truncated Frames (Number of frames chopped off the end of the duration if a Lead Out is defined)", 4, -300, 300);
  evRegisterParameterInt("RepeatedItemCount", "RepeatedItemCount (Number of items to be wrapped from the top of the list to the bottom)", 0, 0, 100);
  evRegisterInfoText("info", PLUGIN_INFO);
  evRegisterTotalSize(48);
  return 0;
}

// ------------------------------------------------------------------ plugin entry points
// 0x10001c10 _PLUGIN_SAVE
PLUGINFUNC void PLUGIN_SAVE(void *pData)
{
    static_cast<CI2PlaylistScroller*>(pData)->OnSave();
}

// 0x10001c30 _PLUGIN_GUI_STATUS
PLUGINFUNC void PLUGIN_GUI_STATUS(void *pData)
{
    static_cast<CI2PlaylistScroller*>(pData)->OnUpdateUI();
}

// 0x10001c50 _PLUGIN_CHANGED_CALLBACK
PLUGINFUNC void PLUGIN_CHANGED_CALLBACK(void *pData, int iVarID)
{
    static_cast<CI2PlaylistScroller*>(pData)->OnChanged(iVarID);
}

// 0x10001c70 _PLUGIN_EXEC_ACTION
PLUGINFUNC void PLUGIN_EXEC_ACTION(void *pData, int nID)
{
    static_cast<CI2PlaylistScroller*>(pData)->OnCommand(nID);
}

// 0x10001c90 _PLUGIN_EXEC_PER_FIELD
PLUGINFUNC void PLUGIN_EXEC_PER_FIELD(void *pData)
{
    static_cast<CI2PlaylistScroller*>(pData)->OnExecPerField();
}

// 0x10001cb0 _PLUGIN_CLEANUP_FUNCTION
PLUGINFUNC void PLUGIN_CLEANUP_FUNCTION(void *pData)
{
    static_cast<CI2PlaylistScroller*>(pData)->~CI2PlaylistScroller();
}

// 0x10001cd0 _PLUGIN_INIT_FUNCTION
PLUGINFUNC void PLUGIN_INIT_FUNCTION(void *pData)
{
    new (pData) CI2PlaylistScroller;
}

// 0x10001cf0 _PLUGIN_INIT
PLUGINFUNC void PLUGIN_INIT()
{
    CI2PlaylistScroller::Register();
}
