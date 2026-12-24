// I2RoadLabelManager.h - reconstructed from I2RoadLabelManager.evp (TWC i2 7.0.0.19713, VC9, /Od).
// No PDB was shipped: names that are not SDK/CRT/STL/shapelib names are INFERRED (parameter names,
// the class name from the plugin name and the TWC template of the PDB-backed plugins). Raw output:
// decomp_native/I2RoadLabelManager/ (.c untyped, .named.c after signature matching).
//
// Layout (evRegisterTotalSize(384), VC9 sizes):
//   +0   char*  DesignTargetContainer  (evRegisterParameterContainer, "#<id>")
//   +4   char*  FileName               (shape file, ".shp")
//   +8   int    ShpRoadTypeColumn
//   +12  int    ShpRoadLabelColumn
//   +16  int    PixelStep
//   +20  int    PixelMargin
//   +24  int    m_imageWidth           (texture of the I2Map container)
//   +28  int    m_imageHeight
//   +32  double m_min[4]               [0] west lon, [1] south lat (georefClosest box); [2],[3] unused
//   +64  double m_max[4]               [0] east lon, [1] north lat; [2],[3] unused
//   +96  std::vector<Road*> m_roads    (24 bytes in VC9)
//   +120 char   m_shapeFile[260]       (FileName copied for the worker thread)
//   +380 HANDLE m_thread               (_beginthreadex result)
// INFERRED: m_min/m_max as 4-double arrays (the constructor zeroes all eight doubles; only
// [0] and [1] are ever read).
#pragma once

#include <evCommon.h>
#include <evObjects.h>
#include <windows.h>
#include <string>
#include <vector>
#include <road.h>
#include "shapefil.h"

// INFERRED name. 36 bytes in VC9: the base path (without extension) and the two shapelib handles.
class CShapeFile
{
public:
    std::string name;       // +0
    SHPHandle shp;          // +28
    DBFHandle dbf;          // +32

    CShapeFile(std::string name_, SHPHandle shp_, DBFHandle dbf_);
    ~CShapeFile();
    void Close();
    static CShapeFile *Open(std::string base);
};

class CI2RoadLabelManager
{
public:
    static char const * const PLUGIN_NAME;
    static char const * const PLUGIN_FOLDER;
    static char const * const PLUGIN_INFO;

    void OnDispatcher(unsigned long msg, unsigned long param, unsigned long &ret);
    void OnUpdateUI();
    void OnChanged(int iVarID);
    void Normalize(double x, double y, double *nx, double *ny);
    void OnExecPerField();
    void OnSave();
    static int Register();
    bool BoxVisible(double minX, double maxX, double minY, double maxY);
    bool SegmentVisible(double x1, double x0, double y1, double y0);
    void FreeRoads();
    ~CI2RoadLabelManager();
    CI2RoadLabelManager();
    void Cut(CShapeFile *file, std::vector<Road *> *roads);
    unsigned ThreadMain();
    void OnCommand(int nID);

public:
    char *DesignTargetContainer;
    char *FileName;
    int ShpRoadTypeColumn;
    int ShpRoadLabelColumn;
    int PixelStep;
    int PixelMargin;
    int m_imageWidth;
    int m_imageHeight;
    double m_min[4];
    double m_max[4];
    std::vector<Road *> m_roads;
    char m_shapeFile[260];
    HANDLE m_thread;
};
