// I2RoadLabelDesign.cpp - reconstructed from I2RoadLabelDesign.evp (TWC i2 7.0.0.19713, VC9).
// No PDB was shipped: names are INFERRED (see I2RoadLabelDesign.h); every function carries its
// address in the original image. Built /Od like the original (see the .vcxproj).
//
// Role (docs/ROAD_LABELS.md): a road label design. I2RoadLabelManager copies a template design
// under an I2DesignAutoLayout container, sets RoadLabel (written into the 'Label' text geometry)
// and sends the road ('ROAD'). LabelManager then queries it like any label design ('LBL?',
// 'INIT', 'GETP', 'SETP'); on the layout pass 2 'INIT' builds the candidate positions along the
// road every PixelStep pixels, PixelMargin from both ends, inside the I2Map view.
//
// Shared code compiled into the original from TWC's common headers is taken from
// src/common (labeldata.h: CVizmapsCommon::GetContainerFrame 0x10001520 / Transform 0x10001760 /
// AbsoluteTransform 0x100018F0, CI2MapData 0x10001950; util.h: Util::RebuildNow 0x10001980) and
// src/common/road.h (Road::Length 0x100014A0, Road::PointBefore 0x100014C0).
#include "I2RoadLabelDesign.h"
#include <new>
#include <string.h>
#include <algorithm>

// 0x1000a034 / 0x1000a038 / 0x1000a03c
char const * const CI2RoadLabelDesign::PLUGIN_NAME = "I2RoadLabelDesign";
char const * const CI2RoadLabelDesign::PLUGIN_FOLDER = "I2";
char const * const CI2RoadLabelDesign::PLUGIN_INFO =
    "                                    I2RoadLabelDesign\n"
    "\n";

// INFERRED: a MIN macro. The original evaluates both operands into float temporaries for the
// comparison and then recomputes the chosen operand (/Od, /fp:precise), which is what a macro on
// expressions compiles to.
#define EDGE_MIN(a, b) ((a) <= (b) ? (a) : (b))

// 0x10006330 EdgeDistanceLess::Distance: distance of v to the nearest edge of the map plane.
float EdgeDistanceLess::Distance(evVertex3D &v)
{
    return EDGE_MIN(EDGE_MIN(owner->m_mapRight - v.x, v.x - owner->m_mapLeft),
                    EDGE_MIN(v.y - owner->m_mapBottom, owner->m_mapTop - v.y));
}

// 0x10006420 EdgeDistanceLess::EdgeDistanceLess
EdgeDistanceLess::EdgeDistanceLess(CI2RoadLabelDesign *o)
{
    owner = o;
}

// 0x10006440 CI2RoadLabelDesign::OnUpdateUI (empty)
void CI2RoadLabelDesign::OnUpdateUI()
{
}

// 0x10006450 CI2RoadLabelDesign::OnCommand (empty)
void CI2RoadLabelDesign::OnCommand(int nID)
{
}

// 0x10006460 CI2RoadLabelDesign::OnSave (empty)
void CI2RoadLabelDesign::OnSave()
{
}

// 0x10006470 CI2RoadLabelDesign::Register
int CI2RoadLabelDesign::Register()
{
    evRegisterPlugin(PLUGIN_NAME);
    evRegisterPluginFolder(PLUGIN_FOLDER);
    evRegisterPluginType(2);
    evRegisterParameterString("RoadType", "Road Type", "", 20, 32, "");
    evRegisterParameterString("RoadLabel", "Road Label", "", 20, 32, "");
    evRegisterInfoText("info", PLUGIN_INFO);
    evRegisterTotalSize(128);
    return 0;
}

// 0x10006510 _PLUGIN_SAVE
PLUGINFUNC void PLUGIN_SAVE(void *pData)
{
    CI2RoadLabelDesign *p = (CI2RoadLabelDesign *)pData;
    p->OnSave();
}

// 0x10006530 _PLUGIN_GUI_STATUS
PLUGINFUNC void PLUGIN_GUI_STATUS(void *pData)
{
    CI2RoadLabelDesign *p = (CI2RoadLabelDesign *)pData;
    p->OnUpdateUI();
}

// 0x10006550 _PLUGIN_EXEC_ACTION
PLUGINFUNC void PLUGIN_EXEC_ACTION(void *pData, int nID)
{
    CI2RoadLabelDesign *p = (CI2RoadLabelDesign *)pData;
    p->OnCommand(nID);
}

// 0x10006570 _PLUGIN_INIT
PLUGINFUNC void PLUGIN_INIT()
{
    CI2RoadLabelDesign::Register();
}

// 0x10006580 CI2RoadLabelDesign::SetLabelText (INFERRED name): find the container named 'Label'
// (case-insensitive) among cont and its following siblings, else depth-first in their subtrees,
// and set RoadLabel as the "text" of its Text geometry. 0 = no 'Label' container, 1 = found but
// not set, 2 = set.
int CI2RoadLabelDesign::SetLabelText(CONTAINER cont)
{
    GEOMETRY geom;
    CONTAINER i = cont;
    for (;; i.next())
    {
        if (!i.valid())
        {
            i = cont;
            while (i.valid())
            {
                CONTAINER child = i;
                child.level_down();
                int result = SetLabelText(child);
                if (result > 0)
                    return result;
                i.next();
            }
            return 0;
        }
        char *name;
        if (i.valid() && i.get_name(&name) && stricmp(name, "Label") == 0)
            break;
    }
    if (i.get_geometry(geom))
    {
        char *type;
        if (geom.valid() && geom.get_type(&type) && stricmp(type, "Text") == 0)
        {
            PLUGIN_PARAMETER text("Text", "text");
            text = RoadLabel;
            if (geom.set(text))
                return 2;
        }
    }
    return 1;
}

// 0x10006730 CI2RoadLabelDesign::OnExecPerField: remember the container position once.
void CI2RoadLabelDesign::OnExecPerField()
{
    if (m_firstField)
    {
        VIZ_POSITION pos;
        CONTAINER self;
        self.local();
        self.get_position(pos);
        pos.get(&m_origin.x, &m_origin.y, &m_origin.z);
        m_firstField = false;
    }
}

// 0x10006790 _PLUGIN_EXEC_PER_FIELD
PLUGINFUNC void PLUGIN_EXEC_PER_FIELD(void *pData)
{
    CI2RoadLabelDesign *p = (CI2RoadLabelDesign *)pData;
    p->OnExecPerField();
}

// 0x100067b0 EdgeDistanceLess::operator(): nearer to the plane edge first (ascending).
bool EdgeDistanceLess::operator()(evVertex3D a, evVertex3D b)
{
    float da = Distance(a);
    float db = Distance(b);
    return db > da;
}

// 0x10006820 CI2RoadLabelDesign::MoveToPreset (INFERRED name; 'SETP'): move to the candidate and
// show the container; an index past the candidates hides it.
void CI2RoadLabelDesign::MoveToPreset(int preset)
{
    CONTAINER self;
    self.local();
    if ((unsigned)preset < m_presets.size())
    {
        evVertex3D v = m_presets[preset];
        VIZ_POSITION pos;
        self.get_position(pos);
        pos.set(v.x, v.y, v.z);
        self.set_active(1);
    }
    else
    {
        self.set_active(0);
    }
}

// 0x100068f0 CI2RoadLabelDesign::OnChanged: RoadLabel (1) -> text of the 'Label' container below.
void CI2RoadLabelDesign::OnChanged(int iVarID)
{
    if (iVarID == 1)
    {
        CONTAINER first;
        first.local();
        first.level_down();
        int result = SetLabelText(first);
        if (result == 0)
            EVEREST::viz_printf("Can't find container named 'Label'.\n");
        else if (result == 1)
            EVEREST::viz_printf("Error setting text on 'Label' container.\n");
    }
}

// 0x10006960 _PLUGIN_CHANGED_CALLBACK
PLUGINFUNC void PLUGIN_CHANGED_CALLBACK(void *pData, int iVarID)
{
    CI2RoadLabelDesign *p = (CI2RoadLabelDesign *)pData;
    p->OnChanged(iVarID);
}

// 0x10006980 CI2RoadLabelDesign::~CI2RoadLabelDesign (the Road belongs to the manager)
CI2RoadLabelDesign::~CI2RoadLabelDesign()
{
    m_presets.clear();
}

// 0x100069f0 CI2RoadLabelDesign::CI2RoadLabelDesign
CI2RoadLabelDesign::CI2RoadLabelDesign()
{
    m_road = 0;
    m_pxMargin = 0;
    m_pxStep = 0;
    m_centerLat = 0.0f;
    m_centerLon = 0.0f;
    m_firstField = true;
    m_pass = 0;
    m_viewLeft = 3.4e38f;
    m_viewBottom = 3.4e38f;
    m_viewRight = -3.4e38f;
    m_viewTop = -3.4e38f;
    m_mapLeft = 3.4e38f;
    m_mapBottom = 3.4e38f;
    m_mapRight = -3.4e38f;
    m_mapTop = -3.4e38f;
    m_labelHeight = 0.0f;
    m_labelWidth = 0.0f;
}

// 0x10006b10 _PLUGIN_CLEANUP_FUNCTION
PLUGINFUNC void PLUGIN_CLEANUP_FUNCTION(void *pData)
{
    CI2RoadLabelDesign *p = (CI2RoadLabelDesign *)pData;
    p->~CI2RoadLabelDesign();
}

// 0x10006b30 _PLUGIN_INIT_FUNCTION
PLUGINFUNC void PLUGIN_INIT_FUNCTION(void *pData)
{
    CI2RoadLabelDesign *p = (CI2RoadLabelDesign *)pData;
    new (p) CI2RoadLabelDesign;
}

// 0x10006b50 CI2RoadLabelDesign::GetViewRect (INFERRED name): view = world box of the enclosing
// I2Map geometry shrunk by I2Map's clip percentages; plane = the same geometry box untransformed.
void CI2RoadLabelDesign::GetViewRect()
{
    CONTAINER map;
    map.local();
    FUNCTION i2map;
    while (map.valid() && !map.get_function(i2map, "I2Map"))
        map.level_up();
    unsigned long ret;
    if (map.valid())
        i2map.dispatcher(I2MSG_OPTS, (unsigned long)&m_mapData, ret);
    evMatrix mat;
    CVizmapsCommon::AbsoluteTransform(mat, map);
    CVizmapsCommon::GetContainerFrame(map, mat, m_viewLeft, m_viewBottom, m_viewRight, m_viewTop, true);
    float width = m_viewRight - m_viewLeft;
    float height = m_viewTop - m_viewBottom;
    m_viewLeft = width * m_mapData.clipLeft / 100.0 + m_viewLeft;
    m_viewRight = m_viewRight - width * m_mapData.clipRight / 100.0;
    m_viewTop = m_viewTop - height * m_mapData.clipTop / 100.0;
    m_viewBottom = height * m_mapData.clipBottom / 100.0 + m_viewBottom;
    mat.load_identity();    // INFERRED: the call resolves to evMatrix::evMatrix() (0x10004450), as in labeldata.h
    CVizmapsCommon::GetContainerFrame(map, mat, m_mapLeft, m_mapBottom, m_mapRight, m_mapTop, true);
}

// 0x10006d10 CI2RoadLabelDesign::OnDispatcher
void CI2RoadLabelDesign::OnDispatcher(unsigned long msg, unsigned long param, unsigned long &ret)
{
    switch (msg)
    {
    case I2MSG_ROAD:
    {
        CI2RoadLabelManagerMsg *road = (CI2RoadLabelManagerMsg *)param;
        m_road = road->pRoad;
        m_pxStep = road->pxStep;
        m_pxMargin = road->pxMargin;
        m_centerLon = road->centerLon;
        m_centerLat = road->centerLat;
        break;
    }
    case I2MSG_SETP:
    {
        int *preset = (int *)param;
        MoveToPreset(*preset);
        break;
    }
    case I2MSG_PASS:
        m_pass = (int)param;
        break;
    case I2MSG_GETP:
    {
        int *preset = (int *)param;
        if (ret != 0 && m_presets.size() != 0)
        {
            // Literal: no range check of the preset index.
            LabelRet *lr = (LabelRet *)ret;
            lr->presetID = *preset;
            lr->tipX = m_presets[lr->presetID].x;
            lr->tipY = m_presets[lr->presetID].y;
            lr->labelBBoxLeft = lr->tipX - m_labelWidth * 0.5;
            lr->labelBBoxBottom = lr->tipY - m_labelHeight * 0.5;
            lr->labelBBoxRight = m_labelWidth * 0.5 + lr->tipX;
            lr->labelBBoxTop = m_labelHeight * 0.5 + lr->tipY;
        }
        break;
    }
    case I2MSG_INIT:
    {
        GetViewRect();
        LabelRet *lr = (LabelRet *)ret;
        memset(lr, 0, sizeof(LabelRet));
        lr->supportedAlgorithms = 2;
        lr->collisionMode = 1;
        lr->cullingMode = 0;
        lr->priorityMode = 1;
        lr->viewDistanceMode = 0;
        lr->lat = m_centerLat;
        lr->lon = m_centerLon;
        lr->origTipX = 0.0f;
        lr->origTipY = 0.0f;
        lr->origTipZ = m_origin.z;
        lr->numPresets = 0;
        if (m_pass == 2)
        {
            CONTAINER self;
            self.local();
            FUNCTION navScale;
            unsigned long navRet;
            if (self.get_function(navScale, "NavScale"))
                navScale.dispatcher(I2MSG_RFSH, 0, navRet);
            Util::RebuildNow(self, false);
            evMatrix mat;
            CVizmapsCommon::AbsoluteTransform(mat, self);
            float left, bottom, right, top;
            CVizmapsCommon::GetContainerFrame(self, mat, left, bottom, right, top, false);
            m_labelWidth = right - left;
            m_labelHeight = top - bottom;
            if (m_road != 0)
            {
                int count = (m_road->Length() + m_pxStep - 1) / m_pxStep;
                m_presets.resize(0);
                m_presets.reserve(count);
                int distance = m_pxMargin;
                int found = 0;
                while (found < count)
                {
                    if (distance > m_road->Length() - m_pxMargin)
                        break;
                    Point *p = m_road->PointBefore(distance);
                    if (p != 0)
                    {
                        float x = (m_mapRight - m_mapLeft) * p->x + m_mapLeft;
                        float y = (m_mapTop - m_mapBottom) * p->y + m_mapBottom;
                        float l = x - m_labelWidth * 0.5;
                        float b = y - m_labelHeight * 0.5;
                        float r = m_labelWidth * 0.5 + x;
                        float t = m_labelHeight * 0.5 + y;
                        if (m_viewLeft <= l && m_viewTop >= t && m_viewRight >= r && m_viewBottom <= b)
                        {
                            m_presets.push_back(evVertex3D(x, y, m_origin.z));
                            ++found;
                        }
                    }
                    distance += m_pxStep;
                }
                lr->numPresets = found;
                std::sort(m_presets.begin(), m_presets.end(), EdgeDistanceLess(this));
            }
            else
            {
                m_presets.clear();
            }
        }
        break;
    }
    case I2MSG_LBLQ:
        ret = I2MSG_TRUE;
        break;
    }
}

// 0x100073b0 _PLUGIN_DISPATCHER_CALLBACK
PLUGINFUNC void PLUGIN_DISPATCHER_CALLBACK(void *pData, unsigned long msg, unsigned long param, unsigned long &ret)
{
    CI2RoadLabelDesign *p = (CI2RoadLabelDesign *)pData;
    p->OnDispatcher(msg, param, ret);
}
