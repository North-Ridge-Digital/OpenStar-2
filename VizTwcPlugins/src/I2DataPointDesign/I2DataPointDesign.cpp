// I2DataPointDesign.cpp - reconstructed from I2DataPointDesign.evp (TWC i2 7.0.0.19713, VC9) and its PDB.
// Original: d:\buildsrc\tags\7.0.0-release\viz-plugins\I2DataPointDesign\I2DataPointDesign.cpp
// (functions in PDB line order 91..469). Every function carries its address in the original image;
// raw output: decomp_native/I2DataPointDesign/. Original compiled without optimization (/Od): each
// statement result is stored to its float variable, which this source reproduces statement by
// statement.
//
// What it does: the label side of a city data point on an i2 map. The instanced design container
// is a child of an I2DesignAutoLayout container; WPosition sends 'LALO' with the projected position,
// and the Vizrt LabelManager drives the placement through 'LBL?', 'INIT', 'GETP' and 'SETP'.
// A Single design offers 1 + 16*MoveStep positions (centre plus rings of 16 directions, up to
// MoveAmount percent of its size, pushed back inside the clipped map frame); a Multi design offers
// one preset per child design that fits inside the frame. See docs/VIZMAPS_PLUGINS.md.
#include "I2DataPointDesign.h"
#include <new>
#include <string.h>
#include <math.h>

// 0x10008024
char const * const CI2DataPointDesign::PLUGIN_NAME =
    "I2DataPointDesign";

// 0x10008028
char const * const CI2DataPointDesign::PLUGIN_FOLDER =
    "I2";

// 0x1000802c
char const * const CI2DataPointDesign::PLUGIN_INFO =
    "                              I2DataPointDesign\n"
    "\n"
    "Purpose:\n"
    "\tThe I2DataPointDesign plugin is used to display a single time period \n"
    "\tof data for a geographic location geo-referenced on a map.  A single\n"
    "\tdesign can be instanced multiple times (with different data) on the \n"
    "\tsame map.\n"
    "\n"
    "\n"
    "Placement:\n"
    "\tThe I2DataPointDesign plugin should be placed on a child of a hidden \n"
    "\tcontainer.\n"
    "\n"
    "\n"
    "Usage:\n"
    "\tOn the I2DataPoint container make sure there is a DataObject, \n"
    "\tControlDPObject, and WPosition plugins.  The DataObject plugin should\n"
    "\thave the data type set and the ControlDPObject should be in Direct \n"
    "\tVALUES mode.\n"
    "\n"
    "\n"
    "Parameters:\n"
    "\tDesign Target Container: The container that each of the instanced\n"
    "\tdata points will be coppied to.  This container will most likely\n"
    "\tcontain an I2AutoDesignLayout plugin.\n"
    "\t\n"
    "\tDesign Type: Must be either Single or Multi.\n"
    "\t\n"
    "\t\tA 'Single' type design is centered on the lat/long and can \n"
    "\t\tmove a certain distance from the center based on the design's \n"
    "\t\tsize.  For instance larger designs can be moved farther from \n"
    "\t\tcenter because some portion of the design will still be on top\n"
    "\t\tof the location.  If after we have moved the design it still \n"
    "\t\toverlaps with another design, it will be hidden.\n"
    "\t\n"
    "\t\tA 'Multi' type design has a number of child designs; of the \n"
    "\t\tchild designs a single design will be selected that doesn\222t \n"
    "\t\toverlap with other designs.  The child designs are all \n"
    "\t\tdesigned relative to the center point of the design so they \n"
    "\t\tdon\222t move.  Child designs can be created for as many \n"
    "\t\tdirections as needed, ex: left, right, up, down, diagonals, \n"
    "\t\tetc.  The first child design will be the primary design and \n"
    "\t\tthe other designs will be attempted in the order they are \n"
    "\t\tlisted in the design tree.  If after we have tried all the \n"
    "\t\tchild designs and it still overlaps with another design, it \n"
    "\t\twill be hidden.\n"
    "\n"
    "Errors:\n"
    "\n"
    "\tmissing required DataObject plugin:\n"
    "\t\tThe DataObject plugin is missing.\n"
    "\n"
    "\tmissing required ControlDPObject plugin:\n"
    "\t\tThe ControlDPObject plugin is missing.\n"
    "\n"
    "\tmissing Design Target Container value:\n"
    "\t\tThe Design Target Container parameter is empty\n"
    "\n"
    "\tshould not be a weather point:\n"
    "\t\tThe WPoint plugin should not be used or The DataObject data \n"
    "\t\ttype should not be WeatherPoint.\n";

// 0x10008030 moves (file-local, .data): unit vectors in 22.5 degree steps counter-clockwise from +x.
static float moves[16][2] =
{
    {  1.0f,         0.0f        },
    {  0.92387953f,  0.38268343f },
    {  0.70710677f,  0.70710677f },
    {  0.38268343f,  0.92387953f },
    {  0.0f,         1.0f        },
    { -0.38268343f,  0.92387953f },
    { -0.70710677f,  0.70710677f },
    { -0.92387953f,  0.38268343f },
    { -1.0f,         0.0f        },
    { -0.92387953f, -0.38268343f },
    { -0.70710677f, -0.70710677f },
    { -0.38268343f, -0.92387953f },
    {  0.0f,        -1.0f        },
    {  0.38268343f, -0.92387953f },
    {  0.70710677f, -0.70710677f },
    {  0.92387953f, -0.38268343f },
};

// ------------------------------------------------------------------ plugin entry points
// 0x100041d0 _PLUGIN_INIT
PLUGINFUNC void PLUGIN_INIT()
{
    CI2DataPointDesign::Register();
}

// 0x10004480 _PLUGIN_INIT_FUNCTION
PLUGINFUNC void PLUGIN_INIT_FUNCTION(void *pData)
{
    new (pData) CI2DataPointDesign;
}

// 0x10004460 _PLUGIN_CLEANUP_FUNCTION
PLUGINFUNC void PLUGIN_CLEANUP_FUNCTION(void *pData)
{
    static_cast<CI2DataPointDesign*>(pData)->~CI2DataPointDesign();
}

// 0x100041b0 _PLUGIN_EXEC_PER_FIELD
PLUGINFUNC void PLUGIN_EXEC_PER_FIELD(void *pData)
{
    static_cast<CI2DataPointDesign*>(pData)->OnExecPerField();
}

// 0x10004190 _PLUGIN_EXEC_ACTION
PLUGINFUNC void PLUGIN_EXEC_ACTION(void *pData, int nID)
{
    static_cast<CI2DataPointDesign*>(pData)->OnCommand(nID);
}

// 0x10004170 _PLUGIN_CHANGED_CALLBACK
PLUGINFUNC void PLUGIN_CHANGED_CALLBACK(void *pData, int iVarID)
{
    static_cast<CI2DataPointDesign*>(pData)->OnChanged(iVarID);
}

// 0x10004150 _PLUGIN_GUI_STATUS
PLUGINFUNC void PLUGIN_GUI_STATUS(void *pData)
{
    static_cast<CI2DataPointDesign*>(pData)->OnUpdateUI();
}

// 0x10004130 _PLUGIN_SAVE
PLUGINFUNC void PLUGIN_SAVE(void *pData)
{
    static_cast<CI2DataPointDesign*>(pData)->OnSave();
}

// 0x100053c0 _PLUGIN_DISPATCHER_CALLBACK
PLUGINFUNC void PLUGIN_DISPATCHER_CALLBACK(void *pData, unsigned long msg, unsigned long param, unsigned long& ret)
{
    static_cast<CI2DataPointDesign*>(pData)->OnDispatcher(msg, param, ret);
}

// ------------------------------------------------------------------ CI2DataPointDesign
// 0x10004080 public: static int __cdecl CI2DataPointDesign::Register(void)
int CI2DataPointDesign::Register()
{
    evRegisterPlugin(PLUGIN_NAME);
    evRegisterPluginFolder(PLUGIN_FOLDER);
    evRegisterPluginType(2);
    const char* designTypeStr[4];
    designTypeStr[0] = "Single";
    designTypeStr[1] = "Multi";
    designTypeStr[2] = "Fixed";
    designTypeStr[3] = NULL;
    evRegisterParameterContainer("DesignTargetContainer", "Design Target Container", "");
    evRegisterParameterRadio("DesignType", "Design Type", 0, designTypeStr);
    evRegisterInfoText("info", PLUGIN_INFO);
    evRegisterTotalSize(sizeof(CI2DataPointDesign));    // 120
    return 0;
}

// 0x100043d0 public: __thiscall CI2DataPointDesign::CI2DataPointDesign(void)
CI2DataPointDesign::CI2DataPointDesign()
{
    m_fLon = 0.0f;
    m_fLat = 0.0f;
    m_Presets = NULL;
    m_PresetCount = 0;
    m_Locked = false;
    clipBBoxLeft = 3.4e38f;
    clipBBoxBottom = 3.4e38f;
    clipBBoxRight = -3.4e38f;
    clipBBoxTop = -3.4e38f;
}

// 0x10004380 public: __thiscall CI2DataPointDesign::~CI2DataPointDesign(void)
CI2DataPointDesign::~CI2DataPointDesign()
{
    delete[] m_Presets;
    m_Presets = NULL;
    m_PresetCount = 0;
}

// 0x10004070 public: void __thiscall CI2DataPointDesign::OnSave(void)
void CI2DataPointDesign::OnSave()
{
}

// 0x10004060 public: void __thiscall CI2DataPointDesign::OnExecPerField(void)
void CI2DataPointDesign::OnExecPerField()
{
}

// 0x10004050 public: void __thiscall CI2DataPointDesign::OnCommand(int)
void CI2DataPointDesign::OnCommand(int nID)
{
}

// 0x10004040 public: void __thiscall CI2DataPointDesign::OnChanged(int)
void CI2DataPointDesign::OnChanged(int iVarID)
{
}

// 0x10004030 public: void __thiscall CI2DataPointDesign::OnUpdateUI(void)
void CI2DataPointDesign::OnUpdateUI()
{
}

// 0x10004310 private: void __thiscall CI2DataPointDesign::UpdateAutoLayoutData(void)
// Asks the parent's I2DesignAutoLayout for MoveAmount / MoveStep / MaxLabels ('OPTS'); keeps the
// previous values (constructor: 0, 4, 0) when the parent has none.
void CI2DataPointDesign::UpdateAutoLayoutData()
{
    CONTAINER parent;
    parent.local();
    parent.level_up();
    FUNCTION fnDesignAutoLayout;
    unsigned long ret;
    if (parent.valid() && parent.get_function(fnDesignAutoLayout, "I2DesignAutoLayout"))
        fnDesignAutoLayout.dispatcher('OPTS', (unsigned long)&m_AutoLayoutData, ret);
}

// 0x10004de0 private: void __thiscall CI2DataPointDesign::UpdateMapData(void)
// Finds the nearest ancestor (or the container itself) with I2Map, gets its clip percentages
// ('OPTS') and computes the clip box: that container's geometry frame in world space, shrunk by
// the percentages. Without an I2Map the walk ends invalid and the frame is that of an invalid
// container (INFERRED: Viz returns no box, so the 3.4e38 sentinels remain).
void CI2DataPointDesign::UpdateMapData()
{
    CONTAINER cont;
    cont.local();
    FUNCTION fnI2Map;
    unsigned long ret;
    while (cont.valid() && !cont.get_function(fnI2Map, "I2Map"))
        cont.level_up();
    if (cont.valid())
        fnI2Map.dispatcher('OPTS', (unsigned long)&m_MapData, ret);

    evMatrix mat;
    CVizmapsCommon::AbsoluteTransform(mat, cont);
    CVizmapsCommon::GetContainerFrame(cont, mat, clipBBoxLeft, clipBBoxBottom, clipBBoxRight, clipBBoxTop, true);
    float clippedWidth = clipBBoxRight - clipBBoxLeft;
    float clippedHeight = clipBBoxTop - clipBBoxBottom;
    clipBBoxLeft += clippedWidth * m_MapData.clipLeft / 100.0;
    clipBBoxRight -= clippedWidth * m_MapData.clipRight / 100.0;
    clipBBoxTop -= clippedHeight * m_MapData.clipTop / 100.0;
    clipBBoxBottom += clippedHeight * m_MapData.clipBottom / 100.0;
}

// 0x10004d90 private: bool __thiscall CI2DataPointDesign::CalcDimensions(struct CI2DataPointDesign::preset *, int)
bool CI2DataPointDesign::CalcDimensions(preset* lr, int preset)
{
    if (DesignType == 0)
        return CalcSingleDesign(lr, preset);
    if (DesignType == 1)
        return CalcMultiDesign(lr, preset);
    return false;
}

// 0x10004670 private: bool __thiscall CI2DataPointDesign::CalcSingleDesign(struct CI2DataPointDesign::preset *, int)
// Candidate `preset` of a Single design: preset 0 is the initial position (step 0), preset p > 0
// is ring (p-1)/16+1 in direction (p-1)%16. The design is moved there; candidates whose frame is
// larger than the clip box or misses it are rejected, a partly outside frame is pushed inside,
// and the push is converted back to container space; the candidate is rejected if the total
// offset from the initial position exceeds MoveAmount percent of the size on either axis.
// Quirks kept from the binary: preset 0 still computes `move` = -1 % 16 = -1 and reads moves[-1]
// (the 4 bytes before the table, multiplied by stepAmt 0); tipY is half the height ABOVE the top.
bool CI2DataPointDesign::CalcSingleDesign(preset* lr, int preset)
{
    int move = preset - 1;
    int step = (preset - 1) / 16 + 1;
    if (preset == 0)
        step = 0;
    move %= 16;

    evMatrix mat;
    CONTAINER cont;
    cont.local();
    SCALING scl;
    float sx, sy, sz;
    mat.load_identity();    // INFERRED: resolves to evMatrix::evMatrix() (ICF-folded load_identity)
    cont.get_scaling(scl);
    scl.get(&sx, &sy, &sz);
    mat.scale(sx, sy, sz);
    // Size of the design at its own scale (position/rotation ignored).
    CVizmapsCommon::GetContainerFrame(cont, mat, lr->labelBBoxLeft, lr->labelBBoxBottom,
                                      lr->labelBBoxRight, lr->labelBBoxTop, false);
    float maxX = (lr->labelBBoxRight - lr->labelBBoxLeft) * m_AutoLayoutData.moveAmount / 100.0;
    float maxY = (lr->labelBBoxTop - lr->labelBBoxBottom) * m_AutoLayoutData.moveAmount / 100.0;
    float stepAmt = (float)step / m_AutoLayoutData.moveSteps;
    float moveX = maxX * stepAmt * moves[move][0];
    float moveY = maxY * stepAmt * moves[move][1];

    VIZ_POSITION pos;
    cont.get_position(pos);
    pos.set(m_InitialPos.x + moveX, m_InitialPos.y + moveY, m_InitialPos.z);
    CVizmapsCommon::AbsoluteTransform(mat, cont);
    CVizmapsCommon::GetContainerFrame(cont, mat, lr->labelBBoxLeft, lr->labelBBoxBottom,
                                      lr->labelBBoxRight, lr->labelBBoxTop, false);
    float labelWidth = lr->labelBBoxRight - lr->labelBBoxLeft;
    float labelHeight = lr->labelBBoxTop - lr->labelBBoxBottom;
    float clippedWidth = clipBBoxRight - clipBBoxLeft;
    float clippedHeight = clipBBoxTop - clipBBoxBottom;

    if (clippedWidth >= labelWidth && clippedHeight >= labelHeight
        && clipBBoxLeft <= lr->labelBBoxRight && clipBBoxRight >= lr->labelBBoxLeft
        && clipBBoxBottom <= lr->labelBBoxTop && clipBBoxTop >= lr->labelBBoxBottom)
    {
        evVertex3D clipTranslate;
        evVertex3D finalPos;

        if (clipBBoxLeft > lr->labelBBoxLeft)
            clipTranslate.set_x(clipBBoxLeft - lr->labelBBoxLeft);
        else if (clipBBoxRight < lr->labelBBoxRight)
            clipTranslate.set_x(clipBBoxRight - lr->labelBBoxRight);

        if (clipBBoxTop < lr->labelBBoxTop)
            clipTranslate.set_y(clipBBoxTop - lr->labelBBoxTop);
        else if (clipBBoxBottom > lr->labelBBoxBottom)
            clipTranslate.set_y(clipBBoxBottom - lr->labelBBoxBottom);

        lr->labelBBoxLeft += clipTranslate.x;
        lr->labelBBoxRight += clipTranslate.x;
        lr->labelBBoxTop += clipTranslate.y;
        lr->labelBBoxBottom += clipTranslate.y;
        lr->tipX = labelWidth * 0.5 + lr->labelBBoxLeft;
        lr->tipY = labelHeight * 0.5 + lr->labelBBoxTop;

        // Container-space position that moves the frame by clipTranslate in world space:
        // p' = inverse(mat * T(-clipTranslate)) * (mat * p).
        finalPos.x = m_InitialPos.x + moveX;
        finalPos.y = m_InitialPos.y + moveY;
        finalPos.z = m_InitialPos.z;
        finalPos *= mat;
        evMatrix clipMat;
        clipMat.load_identity();    // INFERRED: as above
        clipMat.translate(-clipTranslate);
        mat *= clipMat;
        evMatrix invMat(mat);
        invMat.inverse();
        finalPos *= invMat;

        if (fabs(finalPos.x - m_InitialPos.x) <= maxX && fabs(finalPos.y - m_InitialPos.y) <= maxY)
        {
            lr->x = finalPos.x;
            lr->y = finalPos.y;
            lr->z = finalPos.z;
            return true;
        }
        return false;
    }
    return false;
}

// 0x100044a0 private: bool __thiscall CI2DataPointDesign::CalcMultiDesign(struct CI2DataPointDesign::preset *, int)
// Candidate `preset` of a Multi design is its child number `preset`, accepted when the child's
// world frame lies completely inside the clip box.
bool CI2DataPointDesign::CalcMultiDesign(preset* lr, int preset)
{
    evMatrix mat;
    CONTAINER cont;
    cont.local();
    cont.level_down();
    int child = 0;
    while (cont.valid())
    {
        if (child++ == preset)
            break;
        cont.next();
    }
    if (cont.valid())
    {
        CVizmapsCommon::AbsoluteTransform(mat, cont);
        CVizmapsCommon::GetContainerFrame(cont, mat, lr->labelBBoxLeft, lr->labelBBoxBottom,
                                          lr->labelBBoxRight, lr->labelBBoxTop, false);
        if (clipBBoxLeft <= lr->labelBBoxLeft && clipBBoxRight >= lr->labelBBoxRight
            && clipBBoxTop >= lr->labelBBoxTop && clipBBoxBottom <= lr->labelBBoxBottom)
        {
            float labelWidth = lr->labelBBoxRight - lr->labelBBoxLeft;
            float labelHeight = lr->labelBBoxTop - lr->labelBBoxBottom;
            lr->tipX = labelWidth * 0.5 + lr->labelBBoxLeft;
            lr->tipY = labelHeight * 0.5 + lr->labelBBoxTop;
            lr->child = child - 1;
            return true;
        }
    }
    return false;
}

// 0x100041e0 private: void __thiscall CI2DataPointDesign::MoveToPreset(int)
// Applies a preset (no bounds check): Single moves the container, Multi activates exactly the
// chosen child; Fixed only records it.
void CI2DataPointDesign::MoveToPreset(int preset)
{
    m_LockedPreset = m_Presets[preset];
    CONTAINER cont;
    cont.local();
    if (DesignType == 0)
    {
        VIZ_POSITION pos;
        cont.get_position(pos);
        pos.set(m_Presets[preset].x, m_Presets[preset].y, m_Presets[preset].z);
    }
    else if (DesignType == 1)
    {
        int child = m_Presets[preset].child;
        CONTAINER c;
        c.local();
        c.level_down();
        int index = 0;
        while (c.valid())
        {
            c.set_active(index++ == child);
            c.next();
        }
    }
}

// 0x10004f70 public: void __thiscall CI2DataPointDesign::OnDispatcher(unsigned long, unsigned long, unsigned long &)
// LabelManager / WPosition / I2DesignAutoLayout protocol (see labeldata.h, docs/VIZMAPS_PLUGINS.md).
void CI2DataPointDesign::OnDispatcher(unsigned long msg, unsigned long param, unsigned long& ret)
{
    // Message as text, for debugging; not used further.
    char code[5];
    code[0] = (char)(msg >> 24);
    code[1] = (char)(msg >> 16);
    code[2] = (char)(msg >> 8);
    code[3] = (char)msg;
    code[4] = 0;

    LabelParam* lp;
    LabelRet* lr;
    float* ptr;

    switch (msg)
    {
    case 'LBL?':    // only Single and Multi designs take part in the layout
        if (DesignType < 2)
            ret = 'TRUE';
        break;

    case 'GETP':    // report preset lp->m_iPreset (no bounds check)
        lp = (LabelParam*)param;
        if (ret)
        {
            lr = (LabelRet*)ret;
            lr->presetID = lp->m_iPreset;
            lr->tipX = m_Presets[lp->m_iPreset].tipX;
            lr->tipY = m_Presets[lp->m_iPreset].tipY;
            lr->labelBBoxLeft = m_Presets[lp->m_iPreset].labelBBoxLeft;
            lr->labelBBoxBottom = m_Presets[lp->m_iPreset].labelBBoxBottom;
            lr->labelBBoxRight = m_Presets[lp->m_iPreset].labelBBoxRight;
            lr->labelBBoxTop = m_Presets[lp->m_iPreset].labelBBoxTop;
        }
        break;

    case 'INIT':    // describe the label and compute its presets
        {
            UpdateAutoLayoutData();
            UpdateMapData();
            CONTAINER cont;
            cont.local();
            FUNCTION fnNavScale;
            unsigned long navRet;
            if (cont.get_function(fnNavScale, "NavScale"))
                fnNavScale.dispatcher('RFSH', 0, navRet);
            Util::RebuildNow(cont, false);

            LabelParam* initParam = (LabelParam*)param;     // INFERRED: unnamed in the PDB, unused
            LabelRet* initRet = (LabelRet*)ret;
            memset(initRet, 0, sizeof(LabelRet));
            initRet->supportedAlgorithms = 2;       // INFERRED: bit 1 = 1 << ALGORITHM_FALP
            initRet->collisionMode = LabelRet::COLLISION_BBOX_BASED;
            initRet->cullingMode = LabelRet::SCREEN_CULLING_CENTER_OUTSIDE;
            initRet->priorityMode = LabelRet::PRIORITY_NORMAL;
            initRet->viewDistanceMode = 1;
            initRet->lat = m_fLat;
            initRet->lon = m_fLon;
            initRet->origTipX = m_InitialPos.x;
            initRet->origTipY = m_InitialPos.y;
            initRet->origTipZ = m_InitialPos.z;

            VIZ_POSITION pos;
            cont.get_position(pos);
            pos.set(m_InitialPos.x, m_InitialPos.y, m_InitialPos.z);

            int maxPresets;
            if (m_Locked)
                maxPresets = 1;
            else if (DesignType == 0)
                maxPresets = 16 * m_AutoLayoutData.moveSteps + 1;
            else if (DesignType == 1)
            {
                cont.level_down();
                int children = 0;
                while (cont.valid())
                {
                    ++children;
                    cont.next();
                }
                maxPresets = children;
            }
            else
                maxPresets = 0;

            delete[] m_Presets;
            m_PresetCount = 0;
            m_Presets = new preset[maxPresets];
            if (m_Locked)
            {
                m_PresetCount = maxPresets;
                m_Presets[0] = m_LockedPreset;
            }
            else
            {
                for (int i = 0; i < maxPresets; ++i)
                {
                    if (CalcDimensions(&m_Presets[m_PresetCount], i))
                        ++m_PresetCount;
                }
            }
            initRet->numPresets = m_PresetCount;
        }
        break;

    case 'LALO':    // WPosition: lon, lat, projected position
        ptr = (float*)param;
        m_fLon = ptr[0];
        m_fLat = ptr[1];
        m_InitialPos.x = ptr[2];
        m_InitialPos.y = ptr[3];
        m_InitialPos.z = ptr[4];
        break;

    case 'PASS':    // I2DesignAutoLayout: pass 2 locks the preset chosen in the earlier passes
        if (DesignType < 2)
            m_Locked = param > 1;
        break;

    case 'SETP':    // LabelManager: apply the chosen preset
        MoveToPreset(*(int*)param);
        break;
    }
}
