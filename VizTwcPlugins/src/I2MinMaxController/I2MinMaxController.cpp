// I2MinMaxController.cpp - reconstructed from I2MinMaxController.evp (TWC i2 7.0.0.19713, VC9) and its PDB.
// Original: d:\buildsrc\tags\7.0.0-release\viz-plugins\I2MinMaxController\I2MinMaxController.cpp (PDB source list).
// Every function carries its address in the original image; raw output: decomp_native/I2MinMaxController/.
#include "I2MinMaxController.h"
#include <new>

// 0x10003010
char const * const CI2MinMaxController::PLUGIN_NAME = "I2MinMaxController";

// 0x10003014
char const * const CI2MinMaxController::PLUGIN_FOLDER = "I2";

// 0x10003018
char const * const CI2MinMaxController::PLUGIN_INFO =
    "                                   I2MinMaxController\n"
    "\n"
    " This plugin allows the min and max values in a I2DataPoint scene sequence to be\n"
    " calculated and pushed into a plugin that is adjacent to the I2MinMaxController plugin.\n"
    " To date, only the following DataPool plugins are supported:\n"
    "   \n"
    "   DataGraphPoint\n"
    "   DataKeyFrame\n"
    "   DataPosition\n"
    " \n"
    " Only a field in the DataObject type can be supported.\n";

// 0x100018b0 public: void __thiscall CI2MinMaxController::OnUpdateUI(void)
void CI2MinMaxController::OnUpdateUI()
{
  evSendGuiParameterShow("DataRange", this->Mode < 2);
}

// 0x100018e0 public: void __thiscall CI2MinMaxController::OnChanged(int)
void CI2MinMaxController::OnChanged(int iVarID)
{
}

// 0x100018f0 public: void __thiscall CI2MinMaxController::OnCommand(int)
void CI2MinMaxController::OnCommand(int nID)
{
}

// 0x10001900 public: void __thiscall CI2MinMaxController::OnExecPerField(void)
void CI2MinMaxController::OnExecPerField()
{
}

// 0x10001910 public: void __thiscall CI2MinMaxController::OnSave(void)
void CI2MinMaxController::OnSave()
{
}

// 0x10001920 public: __thiscall CI2MinMaxController::~CI2MinMaxController(void)
CI2MinMaxController::~CI2MinMaxController()
{
}

// 0x10001930 public: __thiscall CI2MinMaxController::CI2MinMaxController(void)
CI2MinMaxController::CI2MinMaxController()
{
}

// 0x10001940 public: static int __cdecl CI2MinMaxController::Register(void)
int CI2MinMaxController::Register()
{
  const char *minMaxType[4];

  evRegisterPlugin(PLUGIN_NAME);
  evRegisterPluginFolder(PLUGIN_FOLDER);
  evRegisterPluginType(2);
  evRegisterParameterString("FieldName", "Field Name", "", 32, 128, "");
  evRegisterParameterInt("SequenceGroup", "Sequence Group", 1, 1, 2048);
  minMaxType[0] = "Fixed Max";
  minMaxType[1] = "Fixed Min";
  minMaxType[2] = "Full Range";
  minMaxType[3] = NULL;
  evRegisterParameterRadio("Mode", "Mode", 0, minMaxType);
  evRegisterParameterFloat("DataRange", "Data Range", 20.0, 0.0, 10000.0);
  evRegisterInfoText("info", PLUGIN_INFO);
  evRegisterTotalSize(16);
  return 0;
}

// ------------------------------------------------------------------ plugin entry points
// 0x10001a40 _PLUGIN_SAVE
PLUGINFUNC void PLUGIN_SAVE(void *pData)
{
    static_cast<CI2MinMaxController*>(pData)->OnSave();
}

// 0x10001a60 _PLUGIN_GUI_STATUS
PLUGINFUNC void PLUGIN_GUI_STATUS(void *pData)
{
    static_cast<CI2MinMaxController*>(pData)->OnUpdateUI();
}

// 0x10001a80 _PLUGIN_CHANGED_CALLBACK
PLUGINFUNC void PLUGIN_CHANGED_CALLBACK(void *pData, int iVarID)
{
    static_cast<CI2MinMaxController*>(pData)->OnChanged(iVarID);
}

// 0x10001aa0 _PLUGIN_EXEC_ACTION
PLUGINFUNC void PLUGIN_EXEC_ACTION(void *pData, int nID)
{
    static_cast<CI2MinMaxController*>(pData)->OnCommand(nID);
}

// 0x10001ac0 _PLUGIN_EXEC_PER_FIELD
PLUGINFUNC void PLUGIN_EXEC_PER_FIELD(void *pData)
{
    static_cast<CI2MinMaxController*>(pData)->OnExecPerField();
}

// 0x10001ae0 _PLUGIN_CLEANUP_FUNCTION
PLUGINFUNC void PLUGIN_CLEANUP_FUNCTION(void *pData)
{
    static_cast<CI2MinMaxController*>(pData)->~CI2MinMaxController();
}

// 0x10001b00 _PLUGIN_INIT_FUNCTION
PLUGINFUNC void PLUGIN_INIT_FUNCTION(void *pData)
{
    new (pData) CI2MinMaxController;
}

// 0x10001b20 _PLUGIN_INIT
PLUGINFUNC void PLUGIN_INIT()
{
    CI2MinMaxController::Register();
}
