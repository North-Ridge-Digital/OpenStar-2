// I2RoadLabelDesign.h - reconstructed from I2RoadLabelDesign.evp (TWC i2 7.0.0.19713, VC9, /Od).
// No PDB was shipped: names that are not SDK/CRT/STL names are INFERRED. Raw output:
// decomp_native/I2RoadLabelDesign/ (.c untyped, .named.c after signature matching).
//
// Layout (evRegisterTotalSize(128), VC9 sizes):
//   +0   char*  RoadType        road type characters this template accepts ("" = any)
//   +4   char*  RoadLabel       set by I2RoadLabelManager; OnChanged writes it to the 'Label' text
//   +8   Road*  m_road          } fields of the 'ROAD' message (CI2RoadLabelManagerMsg)
//   +12  int    m_pxStep        }
//   +16  int    m_pxMargin      }
//   +20  float  m_centerLon     }
//   +24  float  m_centerLat     }
//   +28  float  m_labelWidth    world size of the design container's subtree box
//   +32  float  m_labelHeight
//   +36  float  m_mapLeft, +40 m_mapRight, +44 m_mapTop, +48 m_mapBottom
//                               I2Map geometry box, untransformed (the plane roads are mapped to)
//   +52  float  m_viewLeft, +56 m_viewBottom, +60 m_viewRight, +64 m_viewTop
//                               I2Map geometry box in world space, shrunk by the clip percentages
//   +68  CI2MapData m_mapData   ('OPTS' answer of I2Map)
//   +84  evVertex3D m_origin    position of the design container at its first field
//   +96  std::vector<evVertex3D> m_presets   candidate label positions (24 bytes in VC9)
//   +120 bool   m_firstField
//   +124 int    m_pass          'PASS' value; candidates are built on INIT only when it is 2
#pragma once

#include <evCommon.h>
#include <evObjects.h>
#include <vector>
#include <labeldata.h>
#include <util.h>
#include <road.h>

class CI2RoadLabelDesign;

// INFERRED name: std::sort predicate for the presets (0x10006420 ctor, 0x10006330 Distance,
// 0x100067B0 operator()).
struct EdgeDistanceLess
{
    CI2RoadLabelDesign *owner;

    EdgeDistanceLess(CI2RoadLabelDesign *o);
    float Distance(evVertex3D &v);
    bool operator()(evVertex3D a, evVertex3D b);
};

class CI2RoadLabelDesign
{
public:
    static char const * const PLUGIN_NAME;
    static char const * const PLUGIN_FOLDER;
    static char const * const PLUGIN_INFO;

    void OnUpdateUI();
    void OnCommand(int nID);
    void OnSave();
    static int Register();
    int SetLabelText(CONTAINER cont);
    void OnExecPerField();
    void MoveToPreset(int preset);
    void OnChanged(int iVarID);
    ~CI2RoadLabelDesign();
    CI2RoadLabelDesign();
    void GetViewRect();
    void OnDispatcher(unsigned long msg, unsigned long param, unsigned long &ret);

public:
    char *RoadType;
    char *RoadLabel;
    Road *m_road;
    int m_pxStep;
    int m_pxMargin;
    float m_centerLon;
    float m_centerLat;
    float m_labelWidth;
    float m_labelHeight;
    float m_mapLeft;
    float m_mapRight;
    float m_mapTop;
    float m_mapBottom;
    float m_viewLeft;
    float m_viewBottom;
    float m_viewRight;
    float m_viewTop;
    CI2MapData m_mapData;
    evVertex3D m_origin;
    std::vector<evVertex3D> m_presets;
    bool m_firstField;
    int m_pass;
};
