// DirectorTrigger.cpp - reconstructed from DirectorTrigger.evp (TWC i2 7.0.0.19713, VC9) and its PDB.
// Original: d:\buildsrc\tags\7.0.0-release\viz-plugins\DirectorTrigger\DirectorTrigger.cpp (PDB source list).
// Every function carries its address in the original image; raw output: decomp_native/DirectorTrigger/.
//
// The other ~690 functions of the original image are not TWC code: the SDK wrapper classes
// (CONTAINER, SCENE, EVEREST, CAMERA, evMatrix, evVertex3D, ...) are the evPluginLib.lib objects
// evPlugin_*.obj linked whole, and the std::map / std::string members are VC9 STL template
// instantiations. Both come back here from the SDK library and <map>/<string>.
#include "DirectorTrigger.h"
#include <new>
#include <stdio.h>
#include <string.h>

// 0x10019034 -> 0x100139e8
char const * const CDirectorTrigger::PLUGIN_NAME = "DirectorTrigger";

// 0x10019038 -> 0x100139f8
char const * const CDirectorTrigger::PLUGIN_FOLDER = "TWC";

// 0x1001903c -> 0x100139fc
char const * const CDirectorTrigger::PLUGIN_INFO = "DirectorTrigger\n\n";

// Size the original registered: sizeof(CDirectorTrigger) under VC9 (3 parameter pointers,
// SCENE 4, std::map 32 bytes with VC9's _Container_base_aux_alloc_real). INFERRED: the source said
// evRegisterTotalSize(sizeof(CDirectorTrigger)); the v143 std::map is smaller (8 bytes), so the
// literal VC9 value is registered to keep the Viz-allocated block identical (it is >= sizeof here).
static const int kOriginalTotalSize = 48;
static_assert(sizeof(CDirectorTrigger) <= kOriginalTotalSize, "instance must fit the registered block");

// 0x10012490 public: void __thiscall CDirectorTrigger::OnUpdateUI(void)
void CDirectorTrigger::OnUpdateUI()
{
}

// 0x100124a0 private: void __thiscall CDirectorTrigger::TriggerDirector(char const *, char const *)
// Asks the local scene's named director to play the section between two stop points.
void CDirectorTrigger::TriggerDirector(const char *beginEvent, const char *endEvent)
{
    char buffer[256];
    const char *answer = NULL;

    _snprintf(buffer, sizeof(buffer), "-1 #%d*STAGE*DIRECTOR*%s GOTO_TRIO $%s $%s",
              scene.id(), DirectorName, beginEvent, endEvent);
    EVEREST::send_command(buffer, &answer);   // result ignored
}

// 0x10012520 bool __cdecl readline(char * *, char *, unsigned int)
// Copies one '\n'-terminated line of *in into buffer and advances *in. Returns false at the end
// of the text (an unterminated last line is consumed but reported as false) and when
// length - 1 characters were copied without reaching '\n'. '\r' is kept.
bool readline(char **in, char *buffer, unsigned int length)
{
    unsigned int index = 0;
    while (**in)
    {
        char c = *(*in)++;
        buffer[index++] = c;
        if (c == '\n')
        {
            buffer[index - 1] = 0;
            return true;
        }
        if (index == length - 1)
        {
            buffer[index] = 0;
            return false;
        }
    }
    buffer[index] = 0;
    return false;
}

// 0x100125b0 public: void __thiscall CDirectorTrigger::OnCommand(int)
void CDirectorTrigger::OnCommand(int nID)
{
}

// 0x100125c0 public: void __thiscall CDirectorTrigger::OnExecPerField(void)
void CDirectorTrigger::OnExecPerField()
{
}

// 0x100125d0 public: void __thiscall CDirectorTrigger::OnSave(void)
void CDirectorTrigger::OnSave()
{
}

// 0x100125e0 public: static int __cdecl CDirectorTrigger::Register(void)
// String operands checked in the disassembly: every default/check string is "".
int CDirectorTrigger::Register()
{
    evRegisterPlugin(PLUGIN_NAME);
    evRegisterPluginFolder(PLUGIN_FOLDER);
    evRegisterPluginType(2);
    evRegisterParameterString("InputValue", "Input Value", "", 32, 128, "");
    evRegisterParameterString("DirectorName", "Director Name", "", 32, 128, "");
    evRegisterParameterText("DirectorPoints", "", 256, 512);
    evRegisterInfoText("info", PLUGIN_INFO);
    evRegisterTotalSize(kOriginalTotalSize);
    return 0;
}

// ------------------------------------------------------------------ plugin entry points
// 0x100126a0 _PLUGIN_SAVE
PLUGINFUNC void PLUGIN_SAVE(void *pData)
{
    static_cast<CDirectorTrigger*>(pData)->OnSave();
}

// 0x100126c0 _PLUGIN_GUI_STATUS
PLUGINFUNC void PLUGIN_GUI_STATUS(void *pData)
{
    static_cast<CDirectorTrigger*>(pData)->OnUpdateUI();
}

// 0x100126e0 _PLUGIN_EXEC_ACTION
PLUGINFUNC void PLUGIN_EXEC_ACTION(void *pData, int nID)
{
    static_cast<CDirectorTrigger*>(pData)->OnCommand(nID);
}

// 0x10012700 _PLUGIN_EXEC_PER_FIELD
PLUGINFUNC void PLUGIN_EXEC_PER_FIELD(void *pData)
{
    static_cast<CDirectorTrigger*>(pData)->OnExecPerField();
}

// 0x10012720 _PLUGIN_INIT
PLUGINFUNC void PLUGIN_INIT()
{
    CDirectorTrigger::Register();
}

// 0x10012730 public: void __thiscall CDirectorTrigger::OnChanged(int)
// Parameter 0 (InputValue): look the value up and trigger its section.
// Parameter 2 (DirectorPoints): rebuild the value -> (beginEvent, endEvent) table.
// Parameter 1 (DirectorName) needs no action: TriggerDirector reads it when it fires.
void CDirectorTrigger::OnChanged(int iVarID)
{
    if (iVarID == 0)
    {
        std::map<std::string, std::pair<std::string, std::string> >::iterator it = triggers.find(InputValue);
        if (it != triggers.end())
            TriggerDirector(it->second.first.c_str(), it->second.second.c_str());
        else
            EVEREST::viz_printf("CDirectorTrigger: Value \"%s\" not found\n", InputValue);
    }
    else if (iVarID == 2)
    {
        triggers.clear();
        char buffer[128];
        memset(buffer, 0, sizeof(buffer));
        char *line = DirectorPoints;
        while (readline(&line, buffer, sizeof(buffer)))
        {
            char *current = buffer;
            char *space = strchr(buffer, ' ');
            if (space != NULL)
            {
                *space = 0;
                std::string inputValue(current);
                current = space + 1;
                space = strchr(space + 1, ' ');
                if (space != NULL)
                {
                    *space = 0;
                    // Duplicate values overwrite the earlier mapping.
                    triggers[inputValue] = std::pair<std::string, std::string>(current, space + 1);
                    EVEREST::viz_printf("CDirectorTrigger: Value \"%s\" mapped to \"%s\", \"%s\".\n",
                                        inputValue.c_str(), current, space + 1);
                }
            }
        }
    }
}

// 0x10012a50 public: __thiscall CDirectorTrigger::CDirectorTrigger(void)
// Binds the plugin's own scene and parses the saved DirectorPoints. The saved InputValue is not
// triggered here.
CDirectorTrigger::CDirectorTrigger()
{
    scene.local();
    OnChanged(2);
}

// 0x10012ad0 _PLUGIN_CHANGED_CALLBACK
PLUGINFUNC void PLUGIN_CHANGED_CALLBACK(void *pData, int iVarID)
{
    static_cast<CDirectorTrigger*>(pData)->OnChanged(iVarID);
}

// 0x10012af0 _PLUGIN_INIT_FUNCTION
PLUGINFUNC void PLUGIN_INIT_FUNCTION(void *pData)
{
    new (pData) CDirectorTrigger;
}

// 0x10012b10 public: __thiscall CDirectorTrigger::~CDirectorTrigger(void)
CDirectorTrigger::~CDirectorTrigger()
{
}

// 0x10012b30 _PLUGIN_CLEANUP_FUNCTION
PLUGINFUNC void PLUGIN_CLEANUP_FUNCTION(void *pData)
{
    static_cast<CDirectorTrigger*>(pData)->~CDirectorTrigger();
}
