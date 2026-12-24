// I2AudioControl.cpp - reconstructed from I2AudioControl.evp (TWC i2 7.0.0.19713, VC9).
// No PDB was shipped: names are INFERRED (see I2AudioControl.h); every function carries its
// address in the original image. Raw output: decomp_native/I2AudioControl/.
//
// The original was compiled without optimisation (/Od): frame pointers everywhere, no inlining of
// trivial accessors, and dead `mov eax,1 / test eax,eax / je <call>` sequences around calls to an
// empty variadic function (0x10001bb0). That is a trace macro compiled out as `if (1) {} else
// Trace(...)`; it is reproduced as AC_TRACE so the format strings stay where the original has
// them. The project builds this file with optimisation disabled for the same reason (x87 float
// stores at every assignment, see I2AudioControl.vcxproj).
//
// Role (docs/AUDIO_CONTROL.md): Viz DEVICE*4. The i2 controller sends
// `DEVICE*4*PARAMETER*PlayUntil SET <playlist>-<HH:MM:SS:FF>[*<volume>]` while a local audio
// playlist plays; every cycle the plugin ducks the live STAR input to the lowest requested volume
// (EVEREST::SoundVolume channel 0, decoupled) until the requested time code is reached.
#include "I2AudioControl.h"
#include <new>
#include <stdio.h>
#include <string.h>

// 0x10001bb0 (INFERRED: empty trace function; only referenced from dead branches).
static void AcTrace(const char *, ...)
{
}
#define AC_TRACE if (1) {} else AcTrace

// INFERRED: `_api__get_time_code` is imported from viz.exe by the original but neither declared by
// the vendored SDK headers nor exported by the vendored viz.lib. The original reaches it through a
// one-instruction evPluginLib-area thunk at 0x10006630 (`jmp [__imp___api__get_time_code]`), the
// neighbour of EVEREST::DecoupleSoundVolume (0x10006600) and EVEREST::SoundVolume (0x10006610), so
// TWC's newer evPluginLib.lib most likely had an EVEREST wrapper for it. Prototype INFERRED from the
// call site: one pointer argument receiving the current time code as a 30 fps frame count, non-zero
// result on success. The import comes from vizimports.def (I2AudioControl.vcxproj pre-build step).
PLUGIN_EXTERN int _api__get_time_code(int *frames);

// 0x10006630 (INFERRED name, see above).
static int EverestGetTimeCode(int *frames)
{
    return _api__get_time_code(frames);
}

// 0x1000a004 / 0x1000a008 / 0x1000a00c: the folder and info strings are empty in the original
// (both point at the terminating NUL of neighbouring literals in .rdata).
char const * const CI2AudioControl::PLUGIN_NAME = "I2AudioControl";
char const * const CI2AudioControl::PLUGIN_FOLDER = "";
char const * const CI2AudioControl::PLUGIN_INFO = "";

// 0x1000a010: the object device_cmd 27 returns a pointer to. A single int 256 followed by the
// RTTI type descriptors; its meaning for Viz is not established (INFERRED name).
static int s_deviceInfo = 256;

// 0x10001000 _PLUGIN_INIT
PLUGINFUNC void PLUGIN_INIT()
{
    CI2AudioControl::Register();
}

// 0x10001010 _PLUGIN_INIT_FUNCTION
PLUGINFUNC void PLUGIN_INIT_FUNCTION(void *pData)
{
    CI2AudioControl *p = (CI2AudioControl *)pData;
    new (p) CI2AudioControl;
}

// 0x10001030 _PLUGIN_CLEANUP_FUNCTION
PLUGINFUNC void PLUGIN_CLEANUP_FUNCTION(void *pData)
{
    CI2AudioControl *p = (CI2AudioControl *)pData;
    p->~CI2AudioControl();
}

// 0x10001050 _PLUGIN_DEVICE_CMD
PLUGINFUNC void *PLUGIN_DEVICE_CMD(void *pData, int iUnknown, int iCmd, void *pParam)
{
    CI2AudioControl *p = (CI2AudioControl *)pData;
    return p->OnDeviceCmd(iUnknown, iCmd, pParam);
}

// 0x10001080 _PLUGIN_EXEC_PER_CYCLE
PLUGINFUNC void PLUGIN_EXEC_PER_CYCLE(void *pData)
{
    CI2AudioControl *p = (CI2AudioControl *)pData;
    p->OnExecPerCycle();
}

// 0x100010a0 _PLUGIN_EXEC_ACTION
PLUGINFUNC void PLUGIN_EXEC_ACTION(void *pData, int nID)
{
    CI2AudioControl *p = (CI2AudioControl *)pData;
    p->OnCommand(nID);
}

// 0x100010c0 _PLUGIN_CHANGED_CALLBACK
PLUGINFUNC void PLUGIN_CHANGED_CALLBACK(void *pData, int iVarID)
{
    CI2AudioControl *p = (CI2AudioControl *)pData;
    p->OnChanged(iVarID);
}

// 0x100010e0 _PLUGIN_GUI_STATUS
PLUGINFUNC void PLUGIN_GUI_STATUS(void *pData)
{
    CI2AudioControl *p = (CI2AudioControl *)pData;
    p->OnUpdateUI();
}

// 0x10001100 _PLUGIN_SAVE
PLUGINFUNC void PLUGIN_SAVE(void *pData)
{
    CI2AudioControl *p = (CI2AudioControl *)pData;
    p->OnSave();
}

// 0x10001120 CI2AudioControl::Register
int CI2AudioControl::Register()
{
    evRegisterPlugin(PLUGIN_NAME);
    evRegisterPluginFolder(PLUGIN_FOLDER);
    evRegisterPluginType(10);
    evRegisterParameterString("name", "name", "I2 Audio Control", 25, 30, "A-Za-z0-9_/;*");
    evRegisterParameterString("PlayUntil", "PlayUntil", "", 25, 128, "");
    evHideParameter();
    evRegisterParameterString("CancelPlaylist", "CancelPlaylist", "", 25, 128, "");
    evHideParameter();
    evRegisterPushButton("Reset", "Reset", 1);
    evRegisterInfoText("info", PLUGIN_INFO);
    evRegisterTotalSize(104);
    return 0;
}

// 0x10001200 CI2AudioControl::CI2AudioControl
CI2AudioControl::CI2AudioControl()
{
    AC_TRACE("CI2AudioControl::CI2AudioControl:\n");
    m_volume = 100.0f;
    m_clips.reserve(10);
}

// 0x100012a0 CI2AudioControl::~CI2AudioControl (member destructors only)
CI2AudioControl::~CI2AudioControl()
{
}

// 0x10001310 CI2AudioControl::OnSave
int CI2AudioControl::OnSave()
{
    AC_TRACE("CI2AudioControl::OnSave:\n");
    return 1;
}

// 0x10001340 CI2AudioControl::OnCommand: "Reset" (1) forgets every PlayUntil clip
// (0x10002280 = std::vector<CI2AudioControlClip>::clear).
void CI2AudioControl::OnCommand(int nID)
{
    if (nID == 1)
        m_clips.clear();
}

// 0x10001360 CI2AudioControl::OnChanged
//   1 PlayUntil:      "<playlist>-HH:MM:SS:FF*VOL" or "<playlist>-HH:MM:SS:FF" (volume 20)
//   2 CancelPlaylist: erase the clips of that playlist
void CI2AudioControl::OnChanged(int iVarID)
{
    if (iVarID == 1)
    {
        char playlist[132];
        int hours, minutes, seconds, frames, volume;
        char *dash;
        int found;

        EVEREST::viz_printf("I2AudioControl: play until: '%s'.\n", PlayUntil);
        dash = strchr(PlayUntil, '-');
        if (dash != NULL && dash[1] != '\0')
        {
            // Literal: no bound beyond the 128-char parameter limit.
            strncpy(playlist, PlayUntil, dash - PlayUntil);
            playlist[dash - PlayUntil] = '\0';
            found = 0;
            if (sscanf(dash + 1, "%d:%d:%d:%d*%d", &hours, &minutes, &seconds, &frames, &volume) == 5)
            {
                CI2AudioControlClip clip;
                clip.volume = volume;
                clip.playlist = playlist;
                clip.endFrame = frames + 1800 * minutes + 108000 * hours + 30 * seconds;
                m_clips.push_back(clip);
                EVEREST::viz_printf("I2AudioControl: found 5; volume = '%d'.\n", volume);
                found = 1;
            }
            if (!found && sscanf(dash + 1, "%d:%d:%d:%d", &hours, &minutes, &seconds, &frames) == 4)
            {
                CI2AudioControlClip clip;
                clip.volume = 20;
                clip.playlist = playlist;
                clip.endFrame = frames + 1800 * minutes + 108000 * hours + 30 * seconds;
                m_clips.push_back(clip);
                // Literal: prints `volume` (not 20); it is uninitialised unless the 5-field
                // sscanf above got as far as the fifth field.
                EVEREST::viz_printf("I2AudioControl: found 4; volume = '%d'.\n", volume);
            }
        }
    }
    else if (iVarID == 2)
    {
        EVEREST::viz_printf("I2AudioControl: removing clips for playlist '%s'.\n", CancelPlaylist);
        std::string cancel(CancelPlaylist);
        std::vector<CI2AudioControlClip>::iterator it;
        it = m_clips.begin();
        while (it != m_clips.end())
        {
            if ((*it).playlist == cancel)
                it = m_clips.erase(it);
            else
                ++it;
        }
    }
}

// 0x10001710 CI2AudioControl::OnUpdateUI
void CI2AudioControl::OnUpdateUI()
{
}

// 0x10001720 (INFERRED name) end time code reached? Frame counts of one day (108000 per hour);
// an end in hour 23 is reached once the clock wrapped to hour 0, an end in hour 0 is not reached
// while the clock still reads hour 23.
static bool IsExpired(int endFrame, int now)
{
    int nowHour = now / 108000;
    if (endFrame / 108000 == 23 && nowHour == 0)
        return true;
    if (endFrame / 108000 == 0 && nowHour == 23)
        return false;
    return endFrame < now;
}

// 0x10001780 CI2AudioControl::OnExecPerCycle
void CI2AudioControl::OnExecPerCycle()
{
    float target = 100.0f;
    std::map<int, float>::iterator req;
    for (req = m_lastRequests.begin(); req != m_lastRequests.end(); ++req)
        target = (target >= (*req).second) ? (*req).second : target;

    int now = 0;
    if (EverestGetTimeCode(&now))
    {
        std::vector<CI2AudioControlClip>::iterator it;
        it = m_clips.begin();
        while (it != m_clips.end())
        {
            if (IsExpired((*it).endFrame, now))
            {
                it = m_clips.erase(it);
            }
            else
            {
                target = (target >= (float)(*it).volume) ? (float)(*it).volume : target;
                ++it;
            }
        }
    }

    // At most 30 (percent) per cycle towards the target.
    if (m_volume <= target)
    {
        if (m_volume < target)
            target = (target >= m_volume + 30.0) ? m_volume + 30.0 : target;
    }
    else
    {
        target = (target <= m_volume - 30.0) ? m_volume - 30.0 : target;
    }
    m_volume = target;

    m_lastRequests = m_requests;
    m_requests.clear();
    EVEREST::DecoupleSoundVolume(0, true);
    EVEREST::SoundVolume(0, m_volume);
}

// 0x100019e0 CI2AudioControl::OnDeviceCmd (switch on iCmd - 27, jump table 0x10001b68/0x10001b7c:
// 27, 36, 66, 67; every other command returns 0).
void *CI2AudioControl::OnDeviceCmd(int iUnknown, int iCmd, void *pParam)
{
    switch (iCmd)
    {
    case 27:
        return &s_deviceInfo;
    case 36:
        return 0;
    case 66:
    {
        // DEVICEMANAGER::execute_per_clip_change (Videlicet AUDIO_EVIDENCE.md): traced only.
        CI2AudioControlClipChange *change = (CI2AudioControlClipChange *)pParam;
        SCENE scene;
        scene.local();
        AC_TRACE("SCENE %d  \n", scene.id());
        AC_TRACE("Name %s \n", change->name);
        AC_TRACE("ClipAction %d \n", change->clipAction);
        AC_TRACE("ClipLength %f \n", change->clipLength);
        break;
    }
    case 67:
    {
        // Per-scene volume request, applied (as minimum) on the next cycle.
        float *volume = (float *)pParam;
        SCENE scene;
        scene.local();
        if (scene.id() != -1)
        {
            AC_TRACE("SCENE %d  %f \n", scene.id(), *volume);
        }
        else
        {
            AC_TRACE("NO SCENE %d  %f \n", scene.id(), *volume);
        }
        m_requests[scene.id()] = *volume;
        break;
    }
    }
    return 0;
}
