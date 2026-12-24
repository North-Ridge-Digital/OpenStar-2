// labeldata.h - TWC viz-plugins\common\labeldata.h (PDB source list of I2Scroller, I2DataPointDesign,
// I2DesignAutoLayout and I2Map, MD5 D36DF07EDD05514B13DA881F79AC2FE0). Header-only: every function
// below is compiled into each plugin that uses it; addresses cite the I2DataPointDesign copy
// (I2Scroller copy in brackets). PDB line numbers: GetContainerFrame 69-115, Transform 119-142,
// AbsoluteTransform 147-160, CI2DesignAutoLayoutData() 242, CI2MapData() 258.
//
// LabelRet / LabelParam / ContainerLabelData are the data blocks of the Vizrt VizMaps LabelManager
// dispatcher protocol. Their layout in the TWC PDBs (I2DataPointDesign.pdb, I2DesignAutoLayout.pdb)
// equals the one in Vizrt's own LabelManager.pdb (vizmaps_branches9.1 plugins\common\vizmapscommon.h,
// a different file, MD5 EC25317A...): same member names, offsets, nested enums and the LabelParam
// constructor. TWC carried its own copy here.
//
// INFERRED: which of road.h / labeldata.h declares the LabelManager structures. VC9 emits only the
// types a translation unit uses and none of these four PDBs references a type that could only come
// from road.h, so the split cannot be read from them; the structures are placed here by name.
#pragma once

#include <evCommon.h>
#include <evObjects.h>

// ---------------------------------------------------------------------------------------------
// Dispatcher message codes (multi-character constants; FUNCTION::dispatcher(msg, param, ret)).
// Sender -> receiver as found in the code of this repository (see docs/VIZMAPS_PLUGINS.md).
// The names are the constants' ASCII spelling; the original source most likely wrote the
// literals ('INIT' etc.), the binaries only contain the values.
// ---------------------------------------------------------------------------------------------
#define I2MSG_INIT 0x494E4954UL   // 'INIT' I2DesignAutoLayout -> LabelManager (param ContainerLabelData*);
                                  //        LabelManager -> each design (param LabelParam*, ret LabelRet*)
#define I2MSG_PASS 0x50415353UL   // 'PASS' I2DesignAutoLayout -> I2DataPointDesign / I2RoadLabelDesign (param = pass 0/1/2)
#define I2MSG_OPTS 0x4F505453UL   // 'OPTS' design -> I2DesignAutoLayout (param CI2DesignAutoLayoutData*),
                                  //        design -> I2Map (param CI2MapData*)
#define I2MSG_LBLQ 0x4C424C3FUL   // 'LBL?' LabelManager -> design; ret = 'TRUE' if the container is a label
#define I2MSG_TRUE 0x54525545UL   // 'TRUE' answer to 'LBL?'
#define I2MSG_GETP 0x47455450UL   // 'GETP' LabelManager -> design (param LabelParam*, ret LabelRet*): preset data
#define I2MSG_SETP 0x53455450UL   // 'SETP' LabelManager -> design (param int* preset): apply the chosen preset
#define I2MSG_LALO 0x4C414C4FUL   // 'LALO' WPosition -> design (param float[5] lon, lat, x, y, z)
#define I2MSG_RFSH 0x52465348UL   // 'RFSH' I2DataPointDesign -> NavScale (param 0)
#define I2MSG_UDAT 0x55444154UL   // 'UDAT' -> I2Scroller (re-activate, reset scroll count)

// ---------------------------------------------------------------------------------------------
// LabelManager protocol structures (layout from the PDBs; sizes 112 / 24 / 8)
// ---------------------------------------------------------------------------------------------
struct LabelRet
{
    enum { ALGORITHM_OPTIMAL_ANGLES = 0, ALGORITHM_FALP = 1 };
    enum { COLLISION_TIP_BASED = 0, COLLISION_BBOX_BASED = 1 };
    enum { SCREEN_CULLING_CENTER_OUTSIDE = 0, SCREEN_CULLING_ANYTHING_OUTSIDE = 1,
           SCREEN_CULLING_COMPLETE_OUTSIDE = 2, SCREEN_CULLING_NONE = 3 };
    enum { PRIORITY_LOW = 0, PRIORITY_NORMAL = 1, PRIORITY_HIGH = 2 };

    unsigned long supportedAlgorithms;  // +0
    int collisionMode;                  // +4
    int cullingMode;                    // +8
    int viewDistanceMode;               // +12
    int priorityMode;                   // +16
    float tipX;                         // +20
    float tipY;
    float jointX;
    float jointY;
    float captionBBoxLeft;              // +36
    float captionBBoxRight;
    float captionBBoxTop;
    float captionBBoxBottom;
    float labelBBoxLeft;                // +52
    float labelBBoxRight;
    float labelBBoxTop;
    float labelBBoxBottom;
    int numPresets;                     // +68
    int presetID;                       // +72
    unsigned __int64 FeatureID;         // +80
    float lat;                          // +88
    float lon;                          // +92
    float origTipX;                     // +96
    float origTipY;
    float origTipZ;
    int iHopId;                         // +108
};

struct LabelParam
{
    int m_iPreset;          // +0
    float m_fAngle;         // +4
    void* m_pTransformer;   // +8
    bool m_bVisible;        // +12
    float m_fAlphaTime;     // +16
    bool m_bEnableOverlay;  // +20

    // Declared in the PDB type (LF_ONEMETHOD LabelParam); never instantiated by the TWC plugins,
    // so no body was compiled into them.
    LabelParam();
};

struct ContainerLabelData
{
    int m_CWMContainer;     // +0
    int m_LabelContainer;   // +4
};

// ---------------------------------------------------------------------------------------------
// CVizmapsCommon: helpers shared with the Vizrt VizMaps plugins (Videlicet's WPosition notes name a
// CVizmapsCommon::CheckLabel there); this copy declares the members below, PDB field list order.
// ---------------------------------------------------------------------------------------------
class CVizmapsCommon
{
public:
    CVizmapsCommon();
    // Declared (PDB: static int(), static int(float)); not defined in any of the TWC binaries.
    static int CheckLabelOverLay();
    static int FixLong360(float);

    // 0x10001520 (I2DataPointDesign) - world matrix of a container: parent chain applied
    // root-first, identity above the root.
    static void AbsoluteTransform(evMatrix& mat, CONTAINER& cont)
    {
        CONTAINER parent;
        parent = cont;
        parent.level_up();
        if (parent.valid())
            AbsoluteTransform(mat, parent);
        else
            mat.load_identity();    // INFERRED: the call resolves to evMatrix::evMatrix() (0x100017F0)
                                    // because /OPT:ICF folded load_identity into the identical
                                    // constructor body; a constructor cannot be called on a reference.
        Transform(mat, cont);
    }

    // 0x100013B0 [I2Scroller 0x10001330] - post-multiplies the container's local transform:
    // translate(position) * rotate(rotation) * scale(scaling) * translate(center).
    static void Transform(evMatrix& mat, CONTAINER& cont)
    {
        VIZ_POSITION pos;
        ROTATION rot;
        SCALING scl;
        CENTER ctr;
        float px, py, pz;
        float sx, sy, sz;
        float rx, ry, rz;
        float cx, cy, cz;

        cont.get_position(pos);
        cont.get_rotation(rot);
        cont.get_scaling(scl);
        cont.get_center(ctr);
        pos.get(&px, &py, &pz);
        scl.get(&sx, &sy, &sz);
        rot.get(&rx, &ry, &rz);
        ctr.get(&cx, &cy, &cz);

        evVertex3D rot_vec(rx, ry, rz);
        mat.translate(px, py, pz);
        mat.rotate(rot_vec);
        mat.scale(sx, sy, sz);
        mat.translate(cx, cy, cz);
    }

    // 0x10001150 [I2Scroller 0x100010F0] - 2D frame (x/y extent) of the container's bounding box
    // (or of its geometry's box when useGeom) after transforming its eight corners by mat.
    static void GetContainerFrame(CONTAINER& cont, evMatrix& mat, float& left, float& bottom,
                                  float& right, float& top, bool useGeom)
    {
        evVertex3D bbox[8];
        GEOMETRY geom;

        if (useGeom)
        {
            cont.get_geometry(geom);
            geom.get_bounding_box(&bbox[0].x, &bbox[0].y, &bbox[0].z, &bbox[6].x, &bbox[6].y, &bbox[6].z);
        }
        else
            cont.get_bounding_box(&bbox[0].x, &bbox[0].y, &bbox[0].z, &bbox[6].x, &bbox[6].y, &bbox[6].z);

        bbox[1].x = bbox[6].x; bbox[1].y = bbox[0].y; bbox[1].z = bbox[0].z;
        bbox[2].x = bbox[6].x; bbox[2].y = bbox[6].y; bbox[2].z = bbox[0].z;
        bbox[3].x = bbox[0].x; bbox[3].y = bbox[6].y; bbox[3].z = bbox[0].z;
        bbox[4].x = bbox[0].x; bbox[4].y = bbox[0].y; bbox[4].z = bbox[6].z;
        bbox[5].x = bbox[6].x; bbox[5].y = bbox[0].y; bbox[5].z = bbox[6].z;
        bbox[7].x = bbox[0].x; bbox[7].y = bbox[6].y; bbox[7].z = bbox[6].z;

        // 0x7F7FC99E / 0xFF7FC99E: 3.4e38f, not FLT_MAX.
        left = 3.4e38f;
        right = -3.4e38f;
        bottom = 3.4e38f;
        top = -3.4e38f;
        for (int i = 0; i < 8; ++i)
        {
            bbox[i] *= mat;
            if (bbox[i].x < left)   left = bbox[i].x;
            if (bbox[i].x > right)  right = bbox[i].x;
            if (bbox[i].y < bottom) bottom = bbox[i].y;
            if (bbox[i].y > top)    top = bbox[i].y;
        }
    }
};

// ---------------------------------------------------------------------------------------------
// Answer block of the 'OPTS' message to I2DesignAutoLayout (filled by its OnDispatcher).
// ---------------------------------------------------------------------------------------------
class CI2DesignAutoLayoutData
{
public:
    float moveAmount;   // percent of the label size a single design may move
    int moveSteps;      // rings of 16 directions
    int maxLabels;

    // 0x10001580 (I2DataPointDesign)
    CI2DesignAutoLayoutData()
    {
        moveAmount = 0.0f;
        moveSteps = 4;
        maxLabels = 0;
    }
};

// ---------------------------------------------------------------------------------------------
// Answer block of the 'OPTS' message to I2Map: clip percentages of the map frame.
// ---------------------------------------------------------------------------------------------
class CI2MapData
{
public:
    float clipLeft;
    float clipRight;
    float clipTop;
    float clipBottom;

    // 0x100015B0 (I2DataPointDesign) - stores in reverse member order.
    CI2MapData()
    {
        clipBottom = 0.0f;
        clipTop = 0.0f;
        clipRight = 0.0f;
        clipLeft = 0.0f;
    }
};
