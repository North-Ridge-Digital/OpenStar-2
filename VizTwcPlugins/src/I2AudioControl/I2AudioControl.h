// I2AudioControl.h - reconstructed from I2AudioControl.evp (TWC i2 7.0.0.19713, VC9, built /Od).
// The original shipped WITHOUT a PDB: every name below that is not an SDK, CRT or STL name is
// INFERRED (from the strings "CI2AudioControl::CI2AudioControl:\n" / "CI2AudioControl::OnSave:\n",
// the parameter names and the TWC plugin template seen in the PDB-backed plugins).
// Raw output: decomp_native/I2AudioControl/ (I2AudioControl.c = untyped Hex-Rays,
// I2AudioControl.named.c = same database after library/template signature matching).
//
// Layout (evRegisterTotalSize(104) in the original = VC9 sizes, _SECURE_SCL on):
//   +0  char*  name             (evRegisterParameterString "name")
//   +4  char*  PlayUntil        (hidden string)
//   +8  char*  CancelPlaylist   (hidden string)
//   +12 float  m_volume         (ctor: 100.0)
//   +16 std::map<int,float> m_requests      (32 bytes in VC9)
//   +48 std::map<int,float> m_lastRequests  (32 bytes in VC9)
//   +80 std::vector<CI2AudioControlClip> m_clips (24 bytes in VC9; element 36 bytes)
// With v143 the STL members are smaller; the block Viz allocates stays 104 bytes.
#pragma once

#include <evCommon.h>
#include <evObjects.h>
#include <map>
#include <string>
#include <vector>

// INFERRED name. 36 bytes in VC9: std::string (28) + two ints. Built by OnChanged(PlayUntil).
struct CI2AudioControlClip
{
    std::string playlist;   // +0  text of PlayUntil before the first '-'
    int endFrame;           // +28 HH:MM:SS:FF as a 30 fps frame count (108000/h, 1800/min, 30/s)
    int volume;             // +32 0..100, the level the live input is ducked to until endFrame
};

// INFERRED layout of the device_cmd 66 parameter (only traced by the original, see OnDeviceCmd).
struct CI2AudioControlClipChange
{
    int clipAction;         // +0 traced as "ClipAction %d"
    float clipLength;       // +4 traced as "ClipLength %f"
    char *name;             // +8 traced as "Name %s"
};

class CI2AudioControl
{
public:
    static char const * const PLUGIN_NAME;
    static char const * const PLUGIN_FOLDER;
    static char const * const PLUGIN_INFO;

    static int Register();
    CI2AudioControl();
    ~CI2AudioControl();
    int OnSave();
    void OnCommand(int nID);
    void OnChanged(int iVarID);
    void OnUpdateUI();
    void OnExecPerCycle();
    void *OnDeviceCmd(int iUnknown, int iCmd, void *pParam);

public:
    char *name;
    char *PlayUntil;
    char *CancelPlaylist;
    float m_volume;
    std::map<int, float> m_requests;        // device_cmd 67, keyed by SCENE id; this cycle
    std::map<int, float> m_lastRequests;    // previous cycle's requests (the ones applied)
    std::vector<CI2AudioControlClip> m_clips;
};

// Exports that the vendored SDK 2.8 evPlugin_PLUGINFUNC.h does not declare (TWC's SDK was newer,
// docs/SDK_AND_TOOLCHAIN.md). Signatures INFERRED from the original's use of the arguments.
PLUGINFUNC void *PLUGIN_DEVICE_CMD(void *pData, int iUnknown, int iCmd, void *pParam);
PLUGINFUNC void PLUGIN_EXEC_PER_CYCLE(void *pData);
