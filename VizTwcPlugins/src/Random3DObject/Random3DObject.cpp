// Random3DObject.cpp - reconstructed from Random3DObject.evp (TWC i2 7.0.0.19713, VC9) and its PDB.
// Original: d:\buildsrc\tags\7.0.0-release\viz-plugins\Random3DObject\Random3DObject.cpp (PDB source list).
// Every function carries its address in the original image; raw output: decomp_native/Random3DObject/.
//
// What it does: the plugin attaches a DataParameter function to its own container, routes the
// data field named by InputField into its InputString parameter, and whenever InputString or
// InputDirectory changes it lists <data root>/geom/<InputDirectory><InputString>/*.peak, picks one
// file with the CRT rand() (seeded once per instance with timeGetTime()) and makes it the
// container's geometry ("GEOM*<dir><string>/<file without .peak>").
// The SDK wrapper classes (CONTAINER, FUNCTION, PLUGIN_PARAMETER, EVEREST) come from
// evPluginLib.lib; the std::vector<std::string> instantiation is VC9's <vector>.
#include "Random3DObject.h"
#include <new>
#include <string>
#include <vector>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <mmsystem.h>

#pragma comment(lib, "winmm.lib")   // timeGetTime (WINMM.dll import of the original)

// 0x10019034
char const * const CRandom3DObject::PLUGIN_NAME = "Random3DObject";

// 0x10019038
char const * const CRandom3DObject::PLUGIN_FOLDER = "TWC";

// 0x1001903c
char const * const CRandom3DObject::PLUGIN_INFO = "Random3DObject\n\n";

// 0x10011530 public: void __thiscall CRandom3DObject::OnUpdateUI(void)
void CRandom3DObject::OnUpdateUI()
{
    evSendGuiParameterShow("InputString", 0);
}

// 0x10011550 public: void __thiscall CRandom3DObject::OnCommand(int)
void CRandom3DObject::OnCommand(int nID)
{
}

// 0x10011560 public: void __thiscall CRandom3DObject::OnExecPerField(void)
void CRandom3DObject::OnExecPerField()
{
}

// 0x10011570 public: void __thiscall CRandom3DObject::OnSave(void)
void CRandom3DObject::OnSave()
{
}

// 0x10011580 public: __thiscall CRandom3DObject::~CRandom3DObject(void)
CRandom3DObject::~CRandom3DObject()
{
}

// 0x10011590 public: static int __cdecl CRandom3DObject::Register(void)
int CRandom3DObject::Register()
{
    evRegisterPlugin(PLUGIN_NAME);
    evRegisterPluginFolder(PLUGIN_FOLDER);
    evRegisterPluginType(2);
    evRegisterParameterString("InputField", "Field Name", "", 32, 128, "");
    evRegisterParameterString("InputString", "Input String", "", 32, 128, "");
    evRegisterParameterString("InputDirectory", "Input Directory", "", 32, 128, "");
    evRegisterInfoText("info", PLUGIN_INFO);
    evRegisterTotalSize(20);
    return 0;
}

// 0x10011700 public: __thiscall CRandom3DObject::CRandom3DObject(void)
// Ensures a DataParameter function exists on the container and configures it to write the data
// field into this plugin's InputString (paramType 1 = string target, see
// Videlicet docs/DATE_TIME_FORMATTER.md for the DataParameter side), then seeds rand().
CRandom3DObject::CRandom3DObject()
{
    local.local();
    if (local.get_function(dataParameter, "DataParameter") == 0)
    {
        local.create_function("BUILT_IN*FUNCTION*DataParameter");
        local.get_function(dataParameter, "DataParameter");
    }
    if (dataParameter.valid())
    {
        FUNCTION func;
        PLUGIN_PARAMETER fieldName;
        PLUGIN_PARAMETER pluginType;
        PLUGIN_PARAMETER pluginName;
        PLUGIN_PARAMETER paramName;
        PLUGIN_PARAMETER inputField;

        inputField.Init((char*)PLUGIN_NAME, "InputField");
        fieldName.Init("DataParameter", "FieldName");
        pluginType.Init("DataParameter", "paramType");
        pluginName.Init("DataParameter", "functionName");
        paramName.Init("DataParameter", "paramName");

        pluginType = 1;
        pluginName = PLUGIN_NAME;
        paramName = "InputString";

        dataParameter.set(pluginType);
        dataParameter.set(pluginName);
        dataParameter.set(paramName);
        dataParameter.get(fieldName);

        // Copy DataParameter's FieldName into our InputField when it differs (scene loaded with
        // the field configured on DataParameter only).
        if (local.get_function(func, (char*)PLUGIN_NAME))
        {
            inputField = fieldName.get_data_charp();
            if (strcmp(fieldName.get_data_charp(), InputField) != 0)
                func.set(inputField);
        }
        srand(timeGetTime());
    }
}

// Matches "<name>.peak" with at least one character before the dot. The original compares the
// five characters inline (cmp eax,'.' at 0x10011b43 and 0x10011ca4), including the always-true test of the
// terminator at name[len].
static inline bool HasPeakExtension(const char* name, int len)
{
    return len > 5
        && name[len - 5] == '.'
        && name[len - 4] == 'p'
        && name[len - 3] == 'e'
        && name[len - 2] == 'a'
        && name[len - 1] == 'k'
        && name[len] == '\0';
}

// 0x10011a00 public: void __thiscall CRandom3DObject::OnChanged(int)
void CRandom3DObject::OnChanged(int iVarID)
{
    if (iVarID == 0)
    {
        // InputField changed: tell DataParameter which field to deliver ('FIEL' message).
        if (dataParameter.valid())
        {
            unsigned long ret;
            dataParameter.dispatcher(0x4649454C, (unsigned long)InputField, ret);
        }
    }
    else if (iVarID == 1 || iVarID == 2)
    {
        const char* base_dir;
        if (EVEREST::get_data_root_dir(&base_dir))
        {
            char file[MAX_PATH];   // _snprintf count 0x104 (0x10011ab0)
            WIN32_FIND_DATAA ffd;
            _snprintf(file, MAX_PATH, "%s/geom/%s%s/*.*", base_dir, InputDirectory, InputString);
            HANDLE hFind = FindFirstFileA(file, &ffd);
            if (hFind != INVALID_HANDLE_VALUE)
            {
                std::vector<std::string> files;
                do
                {
                    if ((ffd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0)
                    {
                        int len = (int)strlen(ffd.cFileName);
                        if (HasPeakExtension(ffd.cFileName, len))
                            files.push_back(std::string(ffd.cFileName));
                    }
                }
                while (FindNextFileA(hFind, &ffd));

                if (files.size() != 0)
                {
                    // unsigned modulo of the CRT rand() by size() (0x10011c16 call rand, 0x10011c2f div)
                    _snprintf(file, MAX_PATH, "GEOM*%s%s/%s", InputDirectory, InputString,
                              files[rand() % files.size()].c_str());
                    int len = (int)strlen(file);
                    if (HasPeakExtension(file, len))
                    {
                        file[len - 5] = '\0';
                        local.create_geometry(file);
                    }
                }
                FindClose(hFind);
            }
        }
    }
}

// ------------------------------------------------------------------ plugin entry points
// 0x10011650 _PLUGIN_SAVE
PLUGINFUNC void PLUGIN_SAVE(void *pData)
{
    static_cast<CRandom3DObject*>(pData)->OnSave();
}

// 0x10011670 _PLUGIN_GUI_STATUS
PLUGINFUNC void PLUGIN_GUI_STATUS(void *pData)
{
    static_cast<CRandom3DObject*>(pData)->OnUpdateUI();
}

// 0x10011690 _PLUGIN_EXEC_ACTION
PLUGINFUNC void PLUGIN_EXEC_ACTION(void *pData, int nID)
{
    static_cast<CRandom3DObject*>(pData)->OnCommand(nID);
}

// 0x100116b0 _PLUGIN_EXEC_PER_FIELD
PLUGINFUNC void PLUGIN_EXEC_PER_FIELD(void *pData)
{
    static_cast<CRandom3DObject*>(pData)->OnExecPerField();
}

// 0x100116d0 _PLUGIN_CLEANUP_FUNCTION
PLUGINFUNC void PLUGIN_CLEANUP_FUNCTION(void *pData)
{
    static_cast<CRandom3DObject*>(pData)->~CRandom3DObject();
}

// 0x100116f0 _PLUGIN_INIT
PLUGINFUNC void PLUGIN_INIT()
{
    CRandom3DObject::Register();
}

// 0x100119e0 _PLUGIN_INIT_FUNCTION
PLUGINFUNC void PLUGIN_INIT_FUNCTION(void *pData)
{
    new (pData) CRandom3DObject;
}

// 0x10011d70 _PLUGIN_CHANGED_CALLBACK
PLUGINFUNC void PLUGIN_CHANGED_CALLBACK(void *pData, int iVarID)
{
    static_cast<CRandom3DObject*>(pData)->OnChanged(iVarID);
}
