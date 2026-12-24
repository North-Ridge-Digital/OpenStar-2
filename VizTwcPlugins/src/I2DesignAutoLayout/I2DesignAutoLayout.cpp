// I2DesignAutoLayout.cpp - reconstructed from I2DesignAutoLayout.evp (TWC i2 7.0.0.19713, VC9) and its PDB.
// Original: d:\buildsrc\tags\7.0.0-release\viz-plugins\I2DesignAutoLayout\I2DesignAutoLayout.cpp
// (functions in PDB line order 79..350). Every function carries its address in the original image;
// raw output: decomp_native/I2DesignAutoLayout/. Original compiled without optimization (/Od).
//
// What it does: parent of the city (I2DataPointDesign) and road shield (I2RoadLabelDesign) label
// designs of an i2 map. The i2 controller sets MaxLabels and invokes "Place" (button 1) after
// showing the stage at LayoutFrame; Place runs the scene's Vizrt LabelManager over the children in
// three passes and then limits the number of visible road labels. See docs/VIZMAPS_PLUGINS.md.
#include "I2DesignAutoLayout.h"
#include <new>
#include <stdio.h>

// 0x10005020
char const * const CI2DesignAutoLayout::PLUGIN_NAME =
    "I2DesignAutoLayout";

// 0x10005024
char const * const CI2DesignAutoLayout::PLUGIN_FOLDER =
    "I2";

// 0x10005028
char const * const CI2DesignAutoLayout::PLUGIN_INFO =
    "                              I2DesignAutoLayout\n"
    "\n"
    "Purpose:\n"
    "\tThe I2DesignAutoLayout plugin is used by the I2 software to break \n"
    "\tbounding box contention between overlapping data points and/or road \n"
    "   labels on a map.\n"
    "\n"
    "\n"
    "Placement:\n"
    "\tThe I2DesignAutoLayout plugin must be placed on a CHILD container \n"
    "\tof the I2Map container. \n"
    "\n"
    "\n"
    "Usage:\n"
    "\tNone.\n"
    "\n"
    "\n"
    "Parameters:\n"
    "\tMax Movement (Percent): The percentage of the data point's bounding \n"
    "   box size that it can be moved. \n"
    "\t\n"
    "\tMovement Steps: The number attempts the I2DesignAutoLayout will make \n"
    "\tto move the data point until it hits the max movement parameter.\n"
    "   Movement Steps should be kept at as small a value as possible so \n"
    "   rendering performance is not affected. \n"
    "\t\n"
    "\tLayout Frame: The frame number in the stage that should be used to \n"
    "   calculate the data point design bounding box. If the design animates \n"
    "   and changes its size, then the frame where the bounding box is at its \n"
    "   largest size should typically be used. \n"
    "\t\n"
    "\tMax Labels: The maximum number of I2DataPointDesigns and  \n"
    "\tI2RoadLabelDesigns that will be placed on the map. I2DataPointDesigns \n"
    "   will be counted first towards the max value. \n"
    "\t\n"
    "\tWait Frames: The number of frames to wait before trying to calculate \n"
    "\tthe bounding boxes for all designs. Should typically be 0. \n"
    "\n"
    "   Note: Clipping margins are controlled by the parent I2Map plugin.\n"
    "\n"
    "Buttons:\n"
    "\tShow Expert Options: Toggles the Wait Frames control. \n"
    "\t\n"
    "\tPlace Children: Invoked by the I2 software to break contention between\n"
    "\toverlapping data points on a map. \n"
    "\n"
    "\t\n"
    "Errors:\n"
    "\tNone.\n";

// ------------------------------------------------------------------ plugin entry points
// 0x10001e00 _PLUGIN_INIT
PLUGINFUNC void PLUGIN_INIT()
{
    CI2DesignAutoLayout::Register();
}

// 0x10001de0 _PLUGIN_INIT_FUNCTION
PLUGINFUNC void PLUGIN_INIT_FUNCTION(void *pData)
{
    new (pData) CI2DesignAutoLayout;
}

// 0x10001dc0 _PLUGIN_CLEANUP_FUNCTION
PLUGINFUNC void PLUGIN_CLEANUP_FUNCTION(void *pData)
{
    static_cast<CI2DesignAutoLayout*>(pData)->~CI2DesignAutoLayout();
}

// 0x10001da0 _PLUGIN_EXEC_PER_FIELD
PLUGINFUNC void PLUGIN_EXEC_PER_FIELD(void *pData)
{
    static_cast<CI2DesignAutoLayout*>(pData)->OnExecPerField();
}

// 0x100022b0 _PLUGIN_EXEC_ACTION
PLUGINFUNC void PLUGIN_EXEC_ACTION(void *pData, int nID)
{
    static_cast<CI2DesignAutoLayout*>(pData)->OnCommand(nID);
}

// 0x10001d80 _PLUGIN_CHANGED_CALLBACK
PLUGINFUNC void PLUGIN_CHANGED_CALLBACK(void *pData, int iVarID)
{
    static_cast<CI2DesignAutoLayout*>(pData)->OnChanged(iVarID);
}

// 0x10001d60 _PLUGIN_GUI_STATUS
PLUGINFUNC void PLUGIN_GUI_STATUS(void *pData)
{
    static_cast<CI2DesignAutoLayout*>(pData)->OnUpdateUI();
}

// 0x10001d40 _PLUGIN_SAVE
PLUGINFUNC void PLUGIN_SAVE(void *pData)
{
    static_cast<CI2DesignAutoLayout*>(pData)->OnSave();
}

// 0x10001d10 _PLUGIN_DISPATCHER_CALLBACK
PLUGINFUNC void PLUGIN_DISPATCHER_CALLBACK(void *pData, unsigned long msg, unsigned long param, unsigned long& ret)
{
    static_cast<CI2DesignAutoLayout*>(pData)->OnDispatcher(msg, param, ret);
}

// ------------------------------------------------------------------ CI2DesignAutoLayout
// 0x10001c00 public: static int __cdecl CI2DesignAutoLayout::Register(void)
int CI2DesignAutoLayout::Register()
{
    evRegisterPlugin(PLUGIN_NAME);
    evRegisterPluginFolder(PLUGIN_FOLDER);
    evRegisterPluginType(2);
    evRegisterParameterFloat("MoveAmount", "Max Movement (Percent)", 0.0f, 0.0f, 100.0f);
    evRegisterParameterInt("MoveStep", "Movement Steps", 4, 1, 10);
    evRegisterParameterInt("LayoutFrame", "Layout Frame", 0, 0, 2048);
    evRegisterParameterInt("MaxLabels", "Max Labels", 15, 0, 2048);
    evRegisterParameterBool("Advanced", "Show Expert Options", false);
    evRegisterParameterInt("WaitFrames", "Wait Frames", 2, 0, 500);
    evRegisterPushButton("Place", "Place Children", 1);
    evRegisterInfoText("info", PLUGIN_INFO);
    evRegisterTotalSize(sizeof(CI2DesignAutoLayout));   // 28
    return 0;
}

// 0x10001be0 public: __thiscall CI2DesignAutoLayout::CI2DesignAutoLayout(void)
CI2DesignAutoLayout::CI2DesignAutoLayout()
{
    // fnLabelManager is default-constructed (FUNCTION::FUNCTION, folded with the other BASE
    // constructors by /OPT:ICF).
}

// 0x10001bd0 public: __thiscall CI2DesignAutoLayout::~CI2DesignAutoLayout(void)
CI2DesignAutoLayout::~CI2DesignAutoLayout()
{
}

// 0x10001bc0 public: void __thiscall CI2DesignAutoLayout::OnSave(void)
void CI2DesignAutoLayout::OnSave()
{
}

// 0x10001b70 public: void __thiscall CI2DesignAutoLayout::OnDispatcher(unsigned long, unsigned long, unsigned long &)
// 'OPTS' (0x4F505453): copy MoveAmount, MoveStep and MaxLabels into the caller's
// CI2DesignAutoLayoutData (sent by I2DataPointDesign::UpdateAutoLayoutData and I2RoadLabelManager Place).
void CI2DesignAutoLayout::OnDispatcher(unsigned long msg, unsigned long param, unsigned long& ret)
{
    if (msg == 'OPTS')
    {
        ((CI2DesignAutoLayoutData*)param)->moveAmount = moveAmount;
        ((CI2DesignAutoLayoutData*)param)->moveSteps = moveSteps;
        ((CI2DesignAutoLayoutData*)param)->maxLabels = maxLabels;
    }
}

// 0x10002030 private: void __thiscall CI2DesignAutoLayout::DoPass(unsigned long)
// Sends 'PASS' <pass> to the I2RoadLabelDesign and the I2DataPointDesign function of every child.
void CI2DesignAutoLayout::DoPass(unsigned long pass)
{
    CONTAINER cont;
    CONTAINER child;
    unsigned long ret;

    cont.local();
    child = cont;
    child.level_down();
    while (child.valid())
    {
        FUNCTION fnI2RoadLabelDesign;
        FUNCTION fnI2DataPointDesign;
        if (child.get_function(fnI2RoadLabelDesign, "I2RoadLabelDesign"))
            fnI2RoadLabelDesign.dispatcher('PASS', pass, ret);
        if (child.get_function(fnI2DataPointDesign, "I2DataPointDesign"))
            fnI2DataPointDesign.dispatcher('PASS', pass, ret);
        child.next();
    }
}

// 0x10001f20 private: bool __thiscall CI2DesignAutoLayout::DeleteInactive(char const *)
// Deletes (with subtree) every child that has the function `plugin` and is inactive or has an
// alpha object whose value is not above 0 (alpha value unreadable counts as 0). Returns whether
// anything was deleted.
bool CI2DesignAutoLayout::DeleteInactive(const char* plugin)
{
    CONTAINER cont;
    CONTAINER child;
    cont.local();
    child = cont;
    child.level_down();
    bool modified = false;
    while (child.valid())
    {
        int active = 0;
        ALPHA a;
        float alpha = 0.0f;
        FUNCTION fnPlugin;
        if (!child.get_function(fnPlugin, (char*)plugin)
            || (child.get_active(&active) && active
                && (!child.get_alpha(a) || (child.get_alpha(a) && a.get(&alpha) && alpha > 0.0))))
        {
            child.next();
        }
        else
        {
            CONTAINER del;
            del.object_id = child.object_id;
            child.next();
            del.delete_all();
            modified = true;
        }
    }
    return modified;
}

// 0x10001e10 private: void __thiscall CI2DesignAutoLayout::HideInactiveRoadLables(void)
// Counts the visible children (active, and alpha above 0 or no alpha); a visible child that is a
// road label design stays active only while the count is <= MaxLabels. City designs count too but
// are never switched off here.
void CI2DesignAutoLayout::HideInactiveRoadLables()
{
    CONTAINER cont;
    CONTAINER child;
    cont.local();
    int count = 0;
    child = cont;
    child.level_down();
    while (child.valid())
    {
        int active = 0;
        ALPHA a;
        float alpha = 0.0f;
        if (child.get_active(&active) && active
            && (!child.get_alpha(a) || (child.get_alpha(a) && a.get(&alpha) && alpha > 0.0)))
        {
            ++count;
            FUNCTION fnI2RoadLabelDesign;
            if (child.get_function(fnI2RoadLabelDesign, "I2RoadLabelDesign"))
                child.set_active(count <= maxLabels);
        }
        child.next();
    }
}

// 0x100020f0 private: void __thiscall CI2DesignAutoLayout::DoLayout(void)
// INIT the scene's LabelManager with this container (as both CWM and label container), then
//   PASS 0, Recalculate; [if inactive city designs were deleted: PASS 1, Recalculate];
//   PASS 2, Recalculate; HideInactiveRoadLables.
// Recalculate is "1 #<scene id>*FUNCTION*LabelManager*Recalculate INVOKE" through the command
// interpreter; `answer` is reset only once, so after a first success later failures go unnoticed.
void CI2DesignAutoLayout::DoLayout()
{
    SCENE scene;
    CONTAINER cont;
    CONTAINER child;
    scene.local();
    cont.local();
    if (scene.get_function(fnLabelManager, "LabelManager"))
    {
        ContainerLabelData data;
        unsigned long ret;
        data.m_LabelContainer = cont.id();
        data.m_CWMContainer = cont.id();
        fnLabelManager.dispatcher('INIT', (unsigned long)&data, ret);

        char buffer[260];
        const char* answer = NULL;
        DoPass(0);
        _snprintf(buffer, 256, "1 #%d*FUNCTION*LabelManager*Recalculate INVOKE", scene.id());
        if (!EVEREST::send_command(buffer, &answer) || answer == NULL)
            EVEREST::viz_printf("Failed to invoke Recalculate on LabelManager\n");

        if (DeleteInactive("I2DataPointDesign"))
        {
            DoPass(1);
            if (!EVEREST::send_command(buffer, &answer) || answer == NULL)
                EVEREST::viz_printf("Failed to invoke Recalculate on LabelManager\n");
        }

        DoPass(2);
        if (!EVEREST::send_command(buffer, &answer) || answer == NULL)
            EVEREST::viz_printf("Failed to invoke Recalculate on LabelManager\n");

        HideInactiveRoadLables();
    }
}

// 0x10001b60 public: void __thiscall CI2DesignAutoLayout::OnExecPerField(void)
void CI2DesignAutoLayout::OnExecPerField()
{
}

// 0x10002290 public: void __thiscall CI2DesignAutoLayout::OnCommand(int)
void CI2DesignAutoLayout::OnCommand(int nID)
{
    if (nID == 1)   // "Place"
        DoLayout();
}

// 0x10001b50 public: void __thiscall CI2DesignAutoLayout::OnChanged(int)
void CI2DesignAutoLayout::OnChanged(int iVarID)
{
}

// 0x10001b00 public: void __thiscall CI2DesignAutoLayout::OnUpdateUI(void)
void CI2DesignAutoLayout::OnUpdateUI()
{
    evSendGuiParameterShow("Advanced", 0);
    evSendGuiParameterShow("WaitFrames", advanced);
}
