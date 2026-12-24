// DateTimeFormatter.h - reconstructed from DateTimeFormatter.evp (TWC i2 7.0.0.19713, VC9) and its PDB.
// Original: d:\buildsrc\tags\7.0.0-release\viz-plugins\DateTimeFormatter\DateTimeFormatter.h (PDB source list).
// Layout of CDateTimeFormatter = PDB type (decomp_native/DateTimeFormatter/DateTimeFormatter.types.h):
// the four parameter fields are filled by Viz in registration order (see Register), followed by
// the plugin's own SCENE object; evRegisterTotalSize(20) = sizeof(CDateTimeFormatter).
#pragma once

#include <evCommon.h>
#include <evObjects.h>

class CDateTimeFormatter
{
public:
    static char const * const PLUGIN_NAME;
    static char const * const PLUGIN_FOLDER;
    static char const * const PLUGIN_INFO;

    void OnUpdateUI();
    void OnChanged(int iVarID);
    void OnCommand(int nID);
    void OnExecPerField();
    void OnSave();
    ~CDateTimeFormatter();
    CDateTimeFormatter();

    static int Register();

private:
    bool Rebuild();
    bool SetText(const char* value);

public:
    char *InputString;          // +0  "InputString"       (string)
    int InputStringType;        // +4  "InputStringType"   (radio: 0 "string", 1 "time_t")
    char *InputStringFormat;    // +8  "InputStringFormat" (string, default "YYYYMMDDhhmmss")
    char *OutputFormatStr;      // +12 "OutputFormatStr"   (string, default "%c")
    SCENE scene;                // +16 bound to the local scene by the constructor, otherwise unused
};
