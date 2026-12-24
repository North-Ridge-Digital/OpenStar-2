// DirectorTrigger.h - reconstructed from DirectorTrigger.evp (TWC i2 7.0.0.19713, VC9) and its PDB.
// Original: d:\buildsrc\tags\7.0.0-release\viz-plugins\DirectorTrigger\DirectorTrigger.h (PDB source list).
// Layout of CDirectorTrigger = PDB type (decomp_native/DirectorTrigger/DirectorTrigger.types.h).
// Viz fills the three parameter fields in registration order (see Register).
#pragma once

#include <evCommon.h>
#include <evObjects.h>
#include <map>
#include <string>

class CDirectorTrigger
{
public:
    static char const * const PLUGIN_NAME;
    static char const * const PLUGIN_FOLDER;
    static char const * const PLUGIN_INFO;

    // PDB type CDirectorTrigger::Pair (beginEvent, endEvent). The map below is declared with
    // std::pair<std::string, std::string> (PDB type of `triggers`), so this nested struct is not
    // referenced by any recovered function. INFERRED: an unused leftover kept for the type record.
    struct Pair
    {
        std::string beginEvent;
        std::string endEvent;
    };

    void OnUpdateUI();
    void OnChanged(int iVarID);
    void OnCommand(int nID);
    void OnExecPerField();
    void OnSave();
    ~CDirectorTrigger();
    CDirectorTrigger();

    static int Register();

private:
    void TriggerDirector(const char *beginEvent, const char *endEvent);

public:
    // Parameters (offsets 0, 4, 8).
    char *InputValue;       // "InputValue"     string
    char *DirectorName;     // "DirectorName"   string
    char *DirectorPoints;   // "DirectorPoints" text: lines "<value> <beginEvent> <endEvent>\n"

    // Plugin state.
    SCENE scene;                                                        // offset 12
    std::map<std::string, std::pair<std::string, std::string> > triggers; // offset 16 (VC9: 32 bytes)
};
