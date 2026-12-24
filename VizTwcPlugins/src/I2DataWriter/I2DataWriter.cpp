// I2DataWriter.cpp - reconstructed from I2DataWriter.evp (TWC i2 7.0.0.19713, VC9) and its PDB.
// Original: d:\buildsrc\tags\7.0.0-release\viz-plugins\I2DataWriter\I2DataWriter.cpp (PDB source list).
// Every function carries its address in the original image; raw output: decomp_native/I2DataWriter/.
#include "I2DataWriter.h"
#include <new>

// 0x10003010
char const * const CI2DataWriter::PLUGIN_NAME = "I2DataWriter";

// 0x10003014
char const * const CI2DataWriter::PLUGIN_FOLDER = "I2";

// 0x10003018
char const * const CI2DataWriter::PLUGIN_INFO =
    "                                   I2DataWriter\n"
    "\n"
    " This plugin allows data in the DataPool to be written to a data store. \n"
    "   \n"
    " The Source Data Type must be the same as the DataObject Type and must reside on the same container.\n"
    "   \n"
    " The Source Data Field can be any field present in the DataObject.\n"
    "   \n"
    " Target Data Type and Target Data Field are any data record and fields available in the data store.\n"
    "   \n";

// 0x100018b0 public: void __thiscall CI2DataWriter::OnUpdateUI(void)
void CI2DataWriter::OnUpdateUI()
{
}

// 0x100018c0 public: void __thiscall CI2DataWriter::OnChanged(int)
void CI2DataWriter::OnChanged(int iVarID)
{
}

// 0x100018d0 public: void __thiscall CI2DataWriter::OnCommand(int)
void CI2DataWriter::OnCommand(int nID)
{
}

// 0x100018e0 public: void __thiscall CI2DataWriter::OnExecPerField(void)
void CI2DataWriter::OnExecPerField()
{
}

// 0x100018f0 public: void __thiscall CI2DataWriter::OnSave(void)
void CI2DataWriter::OnSave()
{
}

// 0x10001900 public: __thiscall CI2DataWriter::~CI2DataWriter(void)
CI2DataWriter::~CI2DataWriter()
{
}

// 0x10001910 public: __thiscall CI2DataWriter::CI2DataWriter(void)
CI2DataWriter::CI2DataWriter()
{
}

// 0x10001920 public: static int __cdecl CI2DataWriter::Register(void)
int CI2DataWriter::Register()
{
  evRegisterPlugin(PLUGIN_NAME);
  evRegisterPluginFolder(PLUGIN_FOLDER);
  evRegisterPluginType(2);
  evRegisterParameterString("SourceDataType", "Source Data Type Name", "", 32, 128, "");
  evRegisterParameterString("SourceDataField", "Source Data Field Name", "", 32, 128, "");
  evRegisterParameterString("TargetDataType", "Target Data Type Name", "", 32, 128, "");
  evRegisterParameterString("TargetDataField", "Target Data Field Name", "", 32, 128, "");
  evRegisterInfoText("info", PLUGIN_INFO);
  evRegisterTotalSize(16);
  return 0;
}

// ------------------------------------------------------------------ plugin entry points
// 0x10001a10 _PLUGIN_SAVE
PLUGINFUNC void PLUGIN_SAVE(void *pData)
{
    static_cast<CI2DataWriter*>(pData)->OnSave();
}

// 0x10001a30 _PLUGIN_GUI_STATUS
PLUGINFUNC void PLUGIN_GUI_STATUS(void *pData)
{
    static_cast<CI2DataWriter*>(pData)->OnUpdateUI();
}

// 0x10001a50 _PLUGIN_CHANGED_CALLBACK
PLUGINFUNC void PLUGIN_CHANGED_CALLBACK(void *pData, int iVarID)
{
    static_cast<CI2DataWriter*>(pData)->OnChanged(iVarID);
}

// 0x10001a70 _PLUGIN_EXEC_ACTION
PLUGINFUNC void PLUGIN_EXEC_ACTION(void *pData, int nID)
{
    static_cast<CI2DataWriter*>(pData)->OnCommand(nID);
}

// 0x10001a90 _PLUGIN_EXEC_PER_FIELD
PLUGINFUNC void PLUGIN_EXEC_PER_FIELD(void *pData)
{
    static_cast<CI2DataWriter*>(pData)->OnExecPerField();
}

// 0x10001ab0 _PLUGIN_CLEANUP_FUNCTION
PLUGINFUNC void PLUGIN_CLEANUP_FUNCTION(void *pData)
{
    static_cast<CI2DataWriter*>(pData)->~CI2DataWriter();
}

// 0x10001ad0 _PLUGIN_INIT_FUNCTION
PLUGINFUNC void PLUGIN_INIT_FUNCTION(void *pData)
{
    new (pData) CI2DataWriter;
}

// 0x10001af0 _PLUGIN_INIT
PLUGINFUNC void PLUGIN_INIT()
{
    CI2DataWriter::Register();
}
