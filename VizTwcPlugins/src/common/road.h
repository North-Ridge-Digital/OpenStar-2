// road.h - TWC viz-plugins\common\road.h (PDB source list of I2Scroller, I2DataPointDesign,
// I2DesignAutoLayout and I2Map, MD5 19A83726B417359FCEC99A6BE14730AD).
//
// The four PDB-backed vizmaps plugins include this header but never call into it, so no PDB has
// a line record in it. Its types are in the PDBs, though: Point, Road and CI2RoadLabelManagerMsg
// (decomp_native/I2Scroller/I2Scroller.types.h ordinals 277-279; also I2DataPointDesign.types.h).
// The member functions below are recovered from the two PDB-less road label plugins, which
// compiled each of them out of line (/Od); addresses are given for I2RoadLabelManager (M) and
// I2RoadLabelDesign (D). Member function names are INFERRED.
//
// INFERRED: the include chain road.h -> labeldata.h (the vizmaps plugins get labeldata.h
// declarations through "#include <road.h>").
#pragma once

#include "labeldata.h"
#include <math.h>
#include <string.h>

// PDB type (I2Scroller ordinal 277): MSVC long double = double, 16 bytes.
struct Point
{
    long double x;      // normalized 0..1 west -> east of the cut box
    long double y;      // normalized 0..1 south -> north of the cut box
};

// PDB type (I2Scroller ordinal 278): 28 bytes, __declspec(align(2)) in the PDB record (the
// members are naturally aligned anyway; the attribute only reflects the trailing char array).
struct Road
{
    int nParts;             // +0
    int nVertices;          // +4
    int *panPartStart;      // +8  copy of SHPObject.panPartStart (or the cut's own part list)
    Point *points;          // +12 normalized vertices
    int *distance;          // +16 cumulative pixel length at each vertex (whole pixels)
    char type;              // +20 first character of the road type DBF column ('I','U','S','O',...)
    char label[6];          // +21 road label, at most 5 characters + NUL

    // M 0x100013B0: Road(nParts, partStart, partType, nVertices, x, y, min, max, width, height,
    // type, label). Vertices are normalized into [min,max]; distance[i] is the running sum of the
    // segment lengths in pixels (dx*width, dy*height), truncated to int per vertex. The sum is not
    // reset at part starts; the segment ending at a part's first vertex is simply skipped.
    // panPartType (third argument) is unused.
    Road(int nParts_, int *partStart, int *partType, int nVertices_, double *x, double *y,
         double *min, double *max, int width, int height, char type_, char *label_)
    {
        type = type_;
        nParts = nParts_;
        nVertices = nVertices_;
        panPartStart = new int[nParts_];
        points = new Point[nVertices_];
        distance = new int[nVertices_];
        memcpy(panPartStart, partStart, nParts_ * sizeof(int));
        strncpy(label, label_, 6);
        label[5] = '\0';

        double spanX = max[0] - min[0];
        double spanY = max[1] - min[1];
        double length = 0.0;
        int connected = 0;
        int part = 0;
        for (int i = 0; i < nVertices_; ++i)
        {
            points[i].x = (x[i] - min[0]) / spanX;
            points[i].y = (y[i] - min[1]) / spanY;
            if (part < nParts_ && partStart[part] == i)
            {
                connected = 0;
                ++part;
            }
            if (connected)
            {
                double dx = (points[i].x - points[i - 1].x) * (double)width;
                double dy = (points[i].y - points[i - 1].y) * (double)height;
                length = sqrt(dx * dx + dy * dy) + length;
            }
            distance[i] = (int)length;
            connected = 1;
        }
    }

    // M 0x100015E0 (the destructor body; M 0x10001720 is its scalar deleting destructor)
    ~Road()
    {
        delete[] panPartStart;
        panPartStart = 0;
        delete[] points;
        points = 0;
        delete[] distance;
        distance = 0;
    }

    // M 0x10001650, D 0x100014A0: total length in pixels.
    int Length()
    {
        return distance[nVertices - 1];
    }

    // M 0x10001670 (IDA's FLIRT misnames it Concurrency::...::MarkedForDetachment, same bytes)
    char Type()
    {
        return type;
    }

    // M 0x10001690
    char *Label()
    {
        return label;
    }

    // D 0x100014C0: the last vertex whose cumulative length is below d (no interpolation);
    // NULL when no vertex reaches d.
    Point *PointBefore(int d)
    {
        Point *last = 0;
        for (int i = 0; i < nVertices; ++i)
        {
            if (distance[i] >= d)
                return last;
            last = &points[i];
        }
        return 0;
    }
};

// PDB type (I2Scroller ordinal 279): 'ROAD' message, I2RoadLabelManager -> I2RoadLabelDesign.
struct CI2RoadLabelManagerMsg
{
    Road *pRoad;
    int pxStep;
    int pxMargin;
    float centerLon;
    float centerLat;

    // M 0x100016E0
    CI2RoadLabelManagerMsg(Road *road, int step, int margin, float lon, float lat)
    {
        pRoad = road;
        pxStep = step;
        pxMargin = margin;
        centerLon = lon;
        centerLat = lat;
    }
};

// 'ROAD' is not among src/common/labeldata.h's I2MSG_* constants (the PDB-backed plugins never use it).
#ifndef I2MSG_ROAD
#define I2MSG_ROAD 0x524F4144UL   // 'ROAD' I2RoadLabelManager -> I2RoadLabelDesign (param CI2RoadLabelManagerMsg*)
#endif
