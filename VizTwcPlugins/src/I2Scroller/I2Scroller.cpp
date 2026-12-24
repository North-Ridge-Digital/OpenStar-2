// I2Scroller.cpp - reconstructed from I2Scroller.evp (TWC i2 7.0.0, VC9) and its PDB.
// Original: d:\buildsrc\tags\7.0.0-release\viz-plugins\I2Scroller\I2Scroller.cpp (PDB source list;
// PDB line numbers: PLUGIN_INIT 30 .. OnDispatcher 281). Every function carries its address in the
// original image; raw output: decomp_native/I2Scroller/. The original was compiled without
// optimization (/Od).
//
// What it does: sits on the container of a Viz "Scroller" geometry plugin (crawl). In Play Once
// mode it adapts the scroller speed so the whole content passes in ScrollTime frames and hides a
// container when the scroll ends; in Repeat mode it re-initializes the Scroller geometry after
// the element source changed. The buttons are driven by Viz commands (i2 controller / scroll
// element designs), not by an operator.
#include "I2Scroller.h"
#include <new>
#include <stdio.h>
#include <stdlib.h>

// 0x10006020
char const * const CI2Scroller::PLUGIN_NAME =
    "I2Scroller";

// 0x10006024
char const * const CI2Scroller::PLUGIN_FOLDER =
    "I2";

// 0x10006028
char const * const CI2Scroller::PLUGIN_INFO =
    "";

// ------------------------------------------------------------------ plugin entry points
// 0x100038b0 _PLUGIN_INIT
PLUGINFUNC void PLUGIN_INIT()
{
    CI2Scroller::Register();
}

// 0x10003890 _PLUGIN_INIT_FUNCTION
PLUGINFUNC void PLUGIN_INIT_FUNCTION(void *pData)
{
    new (pData) CI2Scroller;
}

// 0x10003870 _PLUGIN_CLEANUP_FUNCTION
PLUGINFUNC void PLUGIN_CLEANUP_FUNCTION(void *pData)
{
    static_cast<CI2Scroller*>(pData)->~CI2Scroller();
}

// 0x10003a90 _PLUGIN_EXEC_PER_FIELD
PLUGINFUNC void PLUGIN_EXEC_PER_FIELD(void *pData)
{
    static_cast<CI2Scroller*>(pData)->OnExecPerField();
}

// 0x10003dc0 _PLUGIN_EXEC_ACTION
PLUGINFUNC void PLUGIN_EXEC_ACTION(void *pData, int nID)
{
    static_cast<CI2Scroller*>(pData)->OnCommand(nID);
}

// 0x10003850 _PLUGIN_CHANGED_CALLBACK
PLUGINFUNC void PLUGIN_CHANGED_CALLBACK(void *pData, int iVarID)
{
    static_cast<CI2Scroller*>(pData)->OnChanged(iVarID);
}

// 0x10003830 _PLUGIN_GUI_STATUS
PLUGINFUNC void PLUGIN_GUI_STATUS(void *pData)
{
    static_cast<CI2Scroller*>(pData)->OnUpdateUI();
}

// 0x10003810 _PLUGIN_SAVE
PLUGINFUNC void PLUGIN_SAVE(void *pData)
{
    static_cast<CI2Scroller*>(pData)->OnSave();
}

// 0x10003a60 _PLUGIN_DISPATCHER_CALLBACK
PLUGINFUNC void PLUGIN_DISPATCHER_CALLBACK(void *pData, unsigned long msg, unsigned long param, unsigned long& ret)
{
    static_cast<CI2Scroller*>(pData)->OnDispatcher(msg, param, ret);
}

// ------------------------------------------------------------------ CI2Scroller
// 0x10003660 public: static int __cdecl CI2Scroller::Register(void)
int CI2Scroller::Register()
{
    evRegisterPlugin(PLUGIN_NAME);
    evRegisterPluginFolder(PLUGIN_FOLDER);
    evRegisterPluginType(2);
    evRegisterParameterContainer("ScrollElementDesignContainer", "Scroll Element Design Container", "");
    evRegisterParameterContainer("LinkedObjectContainer", "Linked Object Container", "");
    const char* modes[3];
    modes[0] = "Repeat";
    modes[1] = "Play Once";
    modes[2] = NULL;
    evRegisterParameterRadio("Mode", "Scroll Mode", 0, modes);
    evRegisterParameterContainer("HideOnEndContainer", "Hide On End Container", "");
    evRegisterParameterBool("VariableSpeed", "Variable Speed", true);
    evRegisterParameterFloat("MinSpeed", "Min Speed", 0.001f, 0.001f, 10000000.0f);
    evRegisterParameterFloat("MaxSpeed", "Max Speed", 20.0f, 0.001f, 10000000.0f);
    evRegisterParameterInt("ScrollTime", "Scroll Time (frames)", 1800, 0, 99999999);
    evRegisterParameterContainer("TextToSpeechObjectContainer", "Text to Speech Object Container", "");
    evRegisterPushButton("OnElementSourceChanged", "OnElementSourceChanged", 1);
    evRegisterPushButton("OnScrollEvent", "OnScrollEvent", 2);
    evRegisterInfoText("info", PLUGIN_INFO);
    evRegisterTotalSize(sizeof(CI2Scroller));   // 44
    return 0;
}

// 0x10003630 public: __thiscall CI2Scroller::CI2Scroller(void)
CI2Scroller::CI2Scroller()
{
    readyToReInit = false;
    readyToFire = false;
    scrolled = 0;
}

// 0x10003620 public: __thiscall CI2Scroller::~CI2Scroller(void)
CI2Scroller::~CI2Scroller()
{
}

// 0x10003610 public: void __thiscall CI2Scroller::OnSave(void)
void CI2Scroller::OnSave()
{
}

// 0x10003910 public: void __thiscall CI2Scroller::OnExecPerField(void)
// Armed by OnCommand (Repeat mode): asks Viz to reinitialize the container's geometry (the
// Scroller plugin) with "1 GEOM*#<id>*reinitialize INVOKE"; disarms once the command got an answer.
void CI2Scroller::OnExecPerField()
{
    if (readyToFire)
    {
        GEOMETRY geom;
        CONTAINER node;
        node.local();
        if (node.valid())
        {
            if (node.get_geometry(geom))
            {
                if (geom.valid())
                {
                    char buffer[256];
                    const char* answer = NULL;
                    _snprintf(buffer, 256, "1 GEOM*#%d*reinitialize INVOKE", geom.id());
                    if (EVEREST::send_command(buffer, &answer) && answer != NULL)
                    {
                        readyToFire = false;
                        readyToReInit = false;
                    }
                    else
                        EVEREST::viz_printf("I2Scroller: failed to send_command: '%s'.\n", buffer);
                }
                else
                    EVEREST::viz_printf("I2Scroller: geom #%d not valid.\n", geom.id());
            }
            else
                EVEREST::viz_printf("I2Scroller: get_geometry failed for node #%d.\n", node.id());
        }
        else
            // The original passes node.id() although the format has no conversion.
            EVEREST::viz_printf("I2Scroller: node is not valid.\n", node.id());
    }
}

// 0x10003ab0 public: void __thiscall CI2Scroller::OnCommand(int)
// Button 1 OnElementSourceChanged: arm a reinitialize. Button 2 OnScrollEvent:
//  * Repeat (Mode 0): if armed, fire the reinitialize in the next field (OnExecPerField).
//  * Play Once: the first event (scrolled 0) sets the Scroller geometry's speed so that
//    (Scroller width + content width) passes in ScrollTime fields, clamped to [MinSpeed, MaxSpeed]
//    (only with VariableSpeed); every later event deactivates HideOnEndContainer, or the plugin's
//    own container when that parameter is not a valid "#<id>".
void CI2Scroller::OnCommand(int nID)
{
    if (nID == 1)
    {
        readyToReInit = true;
    }
    else if (nID == 2)
    {
        if (Mode != 0)
        {
            if (scrolled++ <= 0)
            {
                if (VariableSpeed)
                {
                    // Content: first child of the second child of this container (the element
                    // list under the Scroller's container structure).
                    CONTAINER cont;
                    CONTAINER self;
                    self.local();
                    cont = self;
                    cont.level_down();
                    cont.next();
                    cont.level_down();
                    Util::RebuildNow(cont, false);

                    evMatrix mat;
                    mat.load_identity();    // INFERRED: resolves to evMatrix::evMatrix() 0x10001670 (ICF)
                    CVizmapsCommon::Transform(mat, cont);
                    float left, bottom, right, top;
                    CVizmapsCommon::GetContainerFrame(cont, mat, left, bottom, right, top, false);
                    float width = right - left;

                    PLUGIN_PARAMETER scrollerWidth("Scroller", "width");
                    PLUGIN_PARAMETER scrollerSpeed("Scroller", "speed");
                    GEOMETRY geom;
                    self.get_geometry(geom);
                    geom.get(scrollerWidth);
                    geom.get(scrollerSpeed);

                    float scrollAmt = scrollerWidth.get_data_float() + width;
                    float fields = (float)ScrollTime;
                    float finalSpeed = scrollAmt / fields;
                    finalSpeed = (finalSpeed < MaxSpeed) ? finalSpeed : MaxSpeed;   // __min
                    finalSpeed = (finalSpeed > MinSpeed) ? finalSpeed : MinSpeed;   // __max
                    scrollerSpeed = finalSpeed;
                    geom.set(scrollerSpeed);
                }
            }
            else
            {
                CONTAINER scroller;
                CONTAINER hide;
                int hide_id = atoi(HideOnEndContainer + 1);     // skip the '#'
                hide.object_id = hide_id;
                if (hide.valid())
                    hide.set_active(0);
                else
                {
                    scroller.local();
                    scroller.set_active(0);
                }
            }
        }
        else if (readyToReInit)
        {
            readyToFire = true;
        }
    }
}

// 0x10003600 public: void __thiscall CI2Scroller::OnChanged(int)
void CI2Scroller::OnChanged(int iVarID)
{
}

// 0x10003510 public: void __thiscall CI2Scroller::OnUpdateUI(void)
void CI2Scroller::OnUpdateUI()
{
    evSendGuiParameterShow("HideOnEndContainer", Mode == 1);
    evSendGuiParameterShow("VariableSpeed", Mode == 1);
    if (Mode == 1 && VariableSpeed)
        evSendGuiParameterShow("MinSpeed", 1);
    else
        evSendGuiParameterShow("MinSpeed", 0);
    if (Mode == 1 && VariableSpeed)
        evSendGuiParameterShow("MaxSpeed", 1);
    else
        evSendGuiParameterShow("MaxSpeed", 0);
    evSendGuiParameterShow("ScrollTime", 0);
    evSendGuiParameterShow("OnElementSourceChanged", 0);
    evSendGuiParameterShow("OnScrollEvent", 0);
}

// 0x100038c0 public: void __thiscall CI2Scroller::OnDispatcher(unsigned long, unsigned long, unsigned long &)
// 'UDAT' (0x55444154): show the container again and restart the Play Once count.
void CI2Scroller::OnDispatcher(unsigned long msg, unsigned long param, unsigned long& ret)
{
    if (msg == 'UDAT')
    {
        CONTAINER cont;
        cont.local();
        cont.set_active(1);
        scrolled = 0;
    }
}
