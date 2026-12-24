// I2RoadLabelManager.cpp - reconstructed from I2RoadLabelManager.evp (TWC i2 7.0.0.19713, VC9).
// No PDB was shipped: names are INFERRED (see I2RoadLabelManager.h); every function carries its
// address in the original image. Built /Od like the original (see the .vcxproj).
//
// Role (docs/ROAD_LABELS.md): "Cut" loads the polyline shapefile FileName on a worker thread,
// keeps the roads whose records touch the lon/lat box of the enclosing I2Map container (cutting
// records that cross it at segment level), and sorts them by road type and pixel length; "Place"
// copies, for the first roads, one of the manager's own I2RoadLabelDesign child templates under
// DesignTargetContainer (an I2DesignAutoLayout container) and sends it the road ('ROAD').
// "Recalculate" is Cut + wait + Place.
#include "I2RoadLabelManager.h"
#include <new>
#include <process.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include <labeldata.h>

// 0x10009038 / 0x1000903c / 0x10009040
char const * const CI2RoadLabelManager::PLUGIN_NAME = "I2RoadLabelManager";
char const * const CI2RoadLabelManager::PLUGIN_FOLDER = "I2";
char const * const CI2RoadLabelManager::PLUGIN_INFO =
    "                                    I2RoadLabelManager\n"
    "\n";

// ---------------------------------------------------------------------------------------------
// CShapeFile (INFERRED name)
// ---------------------------------------------------------------------------------------------

// 0x10004760 CShapeFile::Close
void CShapeFile::Close()
{
    if (shp != 0)
    {
        SHPClose(shp);
        shp = 0;
    }
    if (dbf != 0)
    {
        DBFClose(dbf);
        dbf = 0;
    }
}

// 0x100047b0 CShapeFile::~CShapeFile (0x10001750 is the scalar deleting destructor)
CShapeFile::~CShapeFile()
{
    Close();
}

// 0x100047d0 CShapeFile::CShapeFile
CShapeFile::CShapeFile(std::string name_, SHPHandle shp_, DBFHandle dbf_)
{
    name = name_;
    shp = shp_;
    dbf = dbf_;
}

// 0x10004850 CShapeFile::Open: base path without extension; NULL unless both the .shp and the
// .dbf open.
CShapeFile *CShapeFile::Open(std::string base)
{
    SHPHandle shp = 0;
    DBFHandle dbf = 0;
    shp = SHPOpen((base + ".shp").c_str(), "rb");
    if (shp != 0)
    {
        dbf = DBFOpen((base + ".dbf").c_str(), "rb");
        if (dbf != 0)
            return new CShapeFile(base, shp, dbf);
    }
    if (shp != 0)
    {
        SHPClose(shp);
        shp = 0;
    }
    if (dbf != 0)
    {
        DBFClose(dbf);
        dbf = 0;
    }
    return 0;
}

// ---------------------------------------------------------------------------------------------
// CI2RoadLabelManager
// ---------------------------------------------------------------------------------------------

// 0x10004a00 CI2RoadLabelManager::OnDispatcher (empty)
void CI2RoadLabelManager::OnDispatcher(unsigned long msg, unsigned long param, unsigned long &ret)
{
}

// 0x10004a10 CI2RoadLabelManager::OnUpdateUI: the Cut and Place buttons are always hidden
// (only Recalculate is shown; the controller INVOKEs Cut / Place by name).
void CI2RoadLabelManager::OnUpdateUI()
{
    evSendGuiParameterShow("Cut", 0);
    evSendGuiParameterShow("Place", 0);
}

// 0x10004a40 CI2RoadLabelManager::OnChanged (empty)
void CI2RoadLabelManager::OnChanged(int iVarID)
{
}

// 0x10004a50 CI2RoadLabelManager::Normalize (INFERRED name): lon/lat -> 0..1 in the cut box.
void CI2RoadLabelManager::Normalize(double x, double y, double *nx, double *ny)
{
    *nx = (x - m_min[0]) / (m_max[0] - m_min[0]);
    *ny = (y - m_min[1]) / (m_max[1] - m_min[1]);
}

// 0x10004aa0 CI2RoadLabelManager::OnExecPerField (empty)
void CI2RoadLabelManager::OnExecPerField()
{
}

// 0x10004ab0 CI2RoadLabelManager::OnSave (empty)
void CI2RoadLabelManager::OnSave()
{
}

// 0x10004ac0 CI2RoadLabelManager::Register
int CI2RoadLabelManager::Register()
{
    evRegisterPlugin(PLUGIN_NAME);
    evRegisterPluginFolder(PLUGIN_FOLDER);
    evRegisterPluginType(2);
    evRegisterParameterContainer("DesignTargetContainer", "Design Target Container", "");
    evRegisterParameterFileSelector("FileName", "Shape File", "c:/", ".shp", "*.shp");
    evRegisterParameterInt("ShpRoadTypeColumn", "Road Type Column", 0, 0, 2048);
    evRegisterParameterInt("ShpRoadLabelColumn", "Road Label Column", 1, 0, 2048);
    evRegisterParameterInt("PixelStep", "Pixel Step", 10, 1, 2048);
    evRegisterParameterInt("PixelMargin", "Pixel Margin", 60, 0, 2048);
    evRegisterPushButton("Recalculate", "Recalculate", 1);
    evRegisterPushButton("Cut", "Cut", 2);
    evRegisterPushButton("Place", "Place", 3);
    evRegisterInfoText("info", PLUGIN_INFO);
    evRegisterTotalSize(384);
    return 0;
}

// 0x10004c00 _PLUGIN_DISPATCHER_CALLBACK
PLUGINFUNC void PLUGIN_DISPATCHER_CALLBACK(void *pData, unsigned long msg, unsigned long param, unsigned long &ret)
{
    CI2RoadLabelManager *p = (CI2RoadLabelManager *)pData;
    p->OnDispatcher(msg, param, ret);
}

// 0x10004c30 _PLUGIN_SAVE
PLUGINFUNC void PLUGIN_SAVE(void *pData)
{
    CI2RoadLabelManager *p = (CI2RoadLabelManager *)pData;
    p->OnSave();
}

// 0x10004c50 _PLUGIN_GUI_STATUS
PLUGINFUNC void PLUGIN_GUI_STATUS(void *pData)
{
    CI2RoadLabelManager *p = (CI2RoadLabelManager *)pData;
    p->OnUpdateUI();
}

// 0x10004c70 _PLUGIN_CHANGED_CALLBACK
PLUGINFUNC void PLUGIN_CHANGED_CALLBACK(void *pData, int iVarID)
{
    CI2RoadLabelManager *p = (CI2RoadLabelManager *)pData;
    p->OnChanged(iVarID);
}

// 0x10004c90 _PLUGIN_EXEC_PER_FIELD
PLUGINFUNC void PLUGIN_EXEC_PER_FIELD(void *pData)
{
    CI2RoadLabelManager *p = (CI2RoadLabelManager *)pData;
    p->OnExecPerField();
}

// 0x10004cb0 _PLUGIN_INIT
PLUGINFUNC void PLUGIN_INIT()
{
    CI2RoadLabelManager::Register();
}

// 0x10004cc0 CI2RoadLabelManager::BoxVisible (INFERRED name): does the lon/lat box overlap the
// cut box? Strict comparisons.
bool CI2RoadLabelManager::BoxVisible(double minX, double maxX, double minY, double maxY)
{
    Normalize(minX, minY, &minX, &minY);
    Normalize(maxX, maxY, &maxX, &maxY);
    return maxX > 0.0 && minX < 1.0 && maxY > 0.0 && minY < 1.0;
}

// 0x10004d60 (INFERRED name) std::sort predicate for m_roads: type priority I > U > S > O > other,
// equal types longer road first.
static bool RoadCompare(Road *a, Road *b)
{
    int pa, pb;
    if (a->Type() == b->Type())
        return a->Length() > b->Length();
    switch (a->Type())
    {
    case 'I': pa = 4; break;
    case 'O': pa = 1; break;
    case 'S': pa = 2; break;
    case 'U': pa = 3; break;
    default:  pa = 0; break;
    }
    switch (b->Type())
    {
    case 'I': pb = 4; break;
    case 'O': pb = 1; break;
    case 'S': pb = 2; break;
    case 'U': pb = 3; break;
    default:  pb = 0; break;
    }
    return pa > pb;
}

// 0x10004eb0 CI2RoadLabelManager::SegmentVisible (INFERRED name): bounding box of the segment
// (x1,y1)-(x0,y0) against the cut box.
bool CI2RoadLabelManager::SegmentVisible(double x1, double x0, double y1, double y0)
{
    double maxY = (y0 >= y1) ? y0 : y1;
    double minY = (y0 <= y1) ? y0 : y1;
    double maxX = (x0 >= x1) ? x0 : x1;
    double minX = (x0 <= x1) ? x0 : x1;
    return BoxVisible(minX, maxX, minY, maxY);
}

// 0x10004f60 CI2RoadLabelManager::FreeRoads (INFERRED name)
void CI2RoadLabelManager::FreeRoads()
{
    for (int i = 0; i < (int)m_roads.size(); ++i)
    {
        Road *road = m_roads[i];
        if (road != 0)
            delete road;
    }
    m_roads.clear();
}

// 0x10004fe0 CI2RoadLabelManager::~CI2RoadLabelManager
CI2RoadLabelManager::~CI2RoadLabelManager()
{
    if (m_thread != 0)
    {
        WaitForSingleObject(m_thread, INFINITE);
        CloseHandle(m_thread);
    }
    m_thread = 0;
    FreeRoads();
}

// 0x10005040 CI2RoadLabelManager::CI2RoadLabelManager
CI2RoadLabelManager::CI2RoadLabelManager()
{
    m_min[3] = 0.0;
    m_min[2] = 0.0;
    m_min[1] = 0.0;
    m_min[0] = 0.0;
    m_max[3] = 0.0;
    m_max[2] = 0.0;
    m_max[1] = 0.0;
    m_max[0] = 0.0;
    m_imageHeight = 0;
    m_imageWidth = 0;
    m_thread = 0;
}

// 0x100050c0 _PLUGIN_CLEANUP_FUNCTION
PLUGINFUNC void PLUGIN_CLEANUP_FUNCTION(void *pData)
{
    CI2RoadLabelManager *p = (CI2RoadLabelManager *)pData;
    p->~CI2RoadLabelManager();
}

// 0x100050e0 _PLUGIN_INIT_FUNCTION
PLUGINFUNC void PLUGIN_INIT_FUNCTION(void *pData)
{
    CI2RoadLabelManager *p = (CI2RoadLabelManager *)pData;
    new (p) CI2RoadLabelManager;
}

// 0x10005100 CI2RoadLabelManager::Cut (INFERRED name; worker thread). Hex-Rays loses the body in
// the untyped export; this follows the disassembly / the named export.
void CI2RoadLabelManager::Cut(CShapeFile *file, std::vector<Road *> *roads)
{
    int nEntities = 0;
    int shapeType = 0;
    SHPGetInfo(file->shp, &nEntities, &shapeType, 0, 0);
    printf("Shapefile: %s Type: %s   # of Shapes: %d\n", file->name.c_str(), SHPTypeName(shapeType), nEntities);
    printf("Cut Bounds: (%f,%f) to (%f,%f)\n", m_min[0], m_min[1], m_max[0], m_max[1]);
    if (shapeType != SHPT_ARC)
        return;

    for (int i = 0; i < nEntities; ++i)
    {
        SHPObject *obj = SHPReadObject(file->shp, i);
        if (obj->nParts > 0)
        {
            double minX, minY, maxX, maxY;
            Normalize(obj->dfXMin, obj->dfYMin, &minX, &minY);
            Normalize(obj->dfXMax, obj->dfYMax, &maxX, &maxY);
            // The DBF string buffer is shared: the type character is taken before the label read.
            char type = *DBFReadStringAttribute(file->dbf, obj->nShapeId, ShpRoadTypeColumn);
            char *label = (char *)DBFReadStringAttribute(file->dbf, obj->nShapeId, ShpRoadLabelColumn);
            bool inX = maxX > 0.0 && minX < 1.0;
            bool inY = maxY > 0.0 && minY < 1.0;
            if (inX && inY)
            {
                if (minX < 0.0 || minY < 0.0 || maxX > 1.0 || maxY > 1.0)
                {
                    printf("cut %c-%s\n", type, label);
                    int nOut = 0;
                    int nOutParts = 0;
                    int *partStart = new int[obj->nVertices];
                    double *xs = new double[obj->nVertices];
                    double *ys = new double[obj->nVertices];
                    double prevX = obj->padfX[0];
                    double prevY = obj->padfY[0];
                    int newPart = 1;
                    int havePrev = 0;   // literal: the first segment of a record is never tested
                    int v = 1;
                    int part = 1;
                    while (v < obj->nVertices)
                    {
                        if (part < obj->nParts && obj->panPartStart[part] == v)
                        {
                            havePrev = 0;
                            ++part;
                        }
                        double x = obj->padfX[v];
                        double y = obj->padfY[v];
                        if (havePrev && SegmentVisible(x, prevX, y, prevY))
                        {
                            if (newPart)
                            {
                                partStart[nOutParts++] = nOut;
                                xs[nOut] = prevX;
                                ys[nOut++] = prevY;
                                newPart = 0;
                            }
                            xs[nOut] = x;
                            ys[nOut++] = y;
                        }
                        else
                        {
                            newPart = 1;
                        }
                        prevX = x;
                        prevY = y;
                        havePrev = 1;
                        ++v;
                    }
                    if (nOut > 0)
                    {
                        Road *road = new Road(nOutParts, partStart, 0, nOut, xs, ys, m_min, m_max,
                                              m_imageWidth, m_imageHeight, type, label);
                        roads->push_back(road);
                    }
                    delete[] xs;
                    delete[] ys;
                    delete[] partStart;
                }
                else
                {
                    printf("full copy %c-%s\n", type, label);
                    Road *road = new Road(obj->nParts, obj->panPartStart, obj->panPartType, obj->nVertices,
                                          obj->padfX, obj->padfY, m_min, m_max,
                                          m_imageWidth, m_imageHeight, type, label);
                    roads->push_back(road);
                }
            }
            else
            {
                printf("ignored %c-%s\n", type, label);
            }
        }
        if (obj != 0)
        {
            SHPDestroyObject(obj);
            obj = 0;
        }
    }
    printf("Shapefile cut # of Shapes: %d\n", (int)roads->size());
}

// 0x10005810 CI2RoadLabelManager::ThreadMain (INFERRED name): open "<FileName up to the first
// '.'>.shp/.dbf", cut, sort (0x10002500 = std::sort<Road**, bool(*)(Road*,Road*)>).
unsigned CI2RoadLabelManager::ThreadMain()
{
    char *path = m_shapeFile;
    char *dot = strchr(path, '.');   // 0x10001000: the C++ strchr(char*, int) overload
    if (dot != 0)
    {
        std::string base(path, dot - path);
        CShapeFile *file = CShapeFile::Open(base);
        if (file != 0)
        {
            Cut(file, &m_roads);
            std::sort(m_roads.begin(), m_roads.end(), RoadCompare);
        }
        delete file;
    }
    return 0;
}

// 0x10005950 (IDA: StartAddress) _beginthreadex entry.
static unsigned __stdcall CutThread(void *arg)
{
    return ((CI2RoadLabelManager *)arg)->ThreadMain();
}

// 0x10005960 CI2RoadLabelManager::OnCommand: 1 Recalculate, 2 Cut, 3 Place. Every path answers
// the INVOKE with EVEREST::send_answer (Recalculate answers three times: Cut, Place and its own).
void CI2RoadLabelManager::OnCommand(int nID)
{
    switch (nID)
    {
    case 1:
        OnCommand(2);
        if (m_thread != 0)
            WaitForSingleObject(m_thread, INFINITE);
        OnCommand(3);
        EVEREST::send_answer("OK");
        break;

    case 3:
    {
        if (m_thread != 0 && WaitForSingleObject(m_thread, 0) == WAIT_TIMEOUT)
        {
            EVEREST::send_answer("WORKING");
            break;
        }
        CloseHandle(m_thread);   // literal: also when m_thread is 0
        m_thread = 0;

        CONTAINER dest;
        if (*DesignTargetContainer != '\0' && *DesignTargetContainer == '#')
            dest = atoi(DesignTargetContainer + 1);
        FUNCTION layout;
        if (dest.valid() && dest.get_function(layout, "I2DesignAutoLayout"))
        {
            unsigned long ret;
            CI2DesignAutoLayoutData opts;
            layout.dispatcher(I2MSG_OPTS, (unsigned long)&opts, ret);

            // Delete the road label designs placed by the previous Place.
            CONTAINER child;
            child = dest;
            child.level_down();
            while (child.valid())
            {
                FUNCTION design;
                if (child.get_function(design, "I2RoadLabelDesign"))
                {
                    CONTAINER victim;
                    victim = child;
                    child.next();
                    victim.delete_all();   // 0x100036b0 -> _api__container_delete
                }
                else
                {
                    child.next();
                }
            }

            // INFERRED casts: the sums are stored as float before the division (fstp dword).
            float centerLon = (float)(m_min[0] + m_max[0]) / 2.0;
            float centerLat = (float)(m_min[1] + m_max[1]) / 2.0;
            int remaining = ((int)m_roads.size() >= 2 * opts.maxLabels) ? 2 * opts.maxLabels : (int)m_roads.size();
            for (int i = 0; remaining > 0 && i < (int)m_roads.size(); ++i)
            {
                Road *road = m_roads[i];
                char type = m_roads[i]->Type();
                FUNCTION design;
                // The templates are the manager's own children with an I2RoadLabelDesign whose
                // RoadType is empty or starts with the road's type character.
                child.local();
                child.level_down();
                PLUGIN_PARAMETER roadType("I2RoadLabelDesign", "RoadType");
                PLUGIN_PARAMETER roadLabel("I2RoadLabelDesign", "RoadLabel");
                roadLabel.setNotify();
                while (child.valid())
                {
                    if (child.get_function(design, "I2RoadLabelDesign") && design.get(roadType))
                    {
                        // get_data_charp: the SDK header's inline accessor, compiled out of line
                        // at 0x10001020 (FLIRT misnames it Concurrency::...::GetNodeId).
                        if (roadType.get_data_charp() == 0)
                            break;
                        if (*roadType.get_data_charp() == '\0')
                            break;
                        if (*roadType.get_data_charp() == type)
                            break;
                    }
                    child.next();
                }
                if (child.valid())
                {
                    CI2RoadLabelManagerMsg msg(road, PixelStep, PixelMargin, centerLon, centerLat);
                    if (dest.has_level_down())
                    {
                        CONTAINER last;
                        last = dest;
                        last.level_down();
                        while (last.has_next())
                            last.next();
                        child.copy(last, 1);        // after the last child
                        child = last;
                        child.next();
                        if (child.get_function(design, "I2RoadLabelDesign"))
                        {
                            roadLabel = road->Label();
                            design.set(roadLabel);
                            design.dispatcher(I2MSG_ROAD, (unsigned long)&msg, ret);
                        }
                    }
                    else if (child.copy(dest, 3))   // first child of the empty target
                    {
                        child = dest;
                        child.level_down();
                        if (child.get_function(design, "I2RoadLabelDesign"))
                        {
                            roadLabel = road->Label();
                            design.set(roadLabel);
                            design.dispatcher(I2MSG_ROAD, (unsigned long)&msg, ret);
                        }
                    }
                    --remaining;
                }
                // roadLabel / roadType destroyed here (the lib's ~PLUGIN_PARAMETER, shown as Cleanup).
            }
            EVEREST::send_answer("OK");
        }
        else
        {
            EVEREST::viz_printf("I2DesignAutoLayout: dest not valid\n");
            EVEREST::send_answer("OK");
        }
        break;
    }

    case 2:
    {
        if (m_thread != 0)
        {
            EVEREST::send_answer("ALREADY CUTTING");
            break;
        }
        CONTAINER map;
        map.local();
        FUNCTION i2map;
        while (map.valid() && !map.get_function(i2map, "I2Map"))
            map.level_up();
        GEOREF georef;
        TEXTURE texture;
        if (map.valid()
            && map.get_georefClosest(georef, true)
            && georef.getLonLatBBox(m_min[0], m_max[0], m_min[1], m_max[1])
            && map.get_texture(texture)
            && texture.get_image_width(&m_imageWidth)
            && texture.get_image_height(&m_imageHeight))
        {
            FreeRoads();
            strcpy(m_shapeFile, FileName);
            uintptr_t thread = _beginthreadex(0, 0, CutThread, this, 0, 0);
            // Literal: _beginthreadex returns 0 on failure, so the test is inverted: a started
            // thread prints the failure message, and only then is the handle kept.
            if (thread != (uintptr_t)-1)
            {
                EVEREST::viz_printf("_beginthread: failed\n");
                m_thread = (HANDLE)thread;
            }
            EVEREST::send_answer("OK");
        }
        else
        {
            EVEREST::viz_printf("I2DesignAutoLayout: can't get geo ref or image size\n");
            EVEREST::send_answer("OK");
        }
        break;
    }
    }
}

// 0x100060e0 _PLUGIN_EXEC_ACTION
PLUGINFUNC void PLUGIN_EXEC_ACTION(void *pData, int nID)
{
    CI2RoadLabelManager *p = (CI2RoadLabelManager *)pData;
    p->OnCommand(nID);
}
