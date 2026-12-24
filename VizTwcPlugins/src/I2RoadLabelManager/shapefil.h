// shapefil.h - the part of the shapelib API that I2RoadLabelManager uses (third party, not
// reimplemented; linked against shapelib.dll through shapelib.def). Declarations follow shapelib
// 1.2.x's shapefil.h; the SHPObject layout is the one the original reads (offsets checked against
// I2RoadLabelManager.evp 0x10005100: nShapeId +4, nParts +8, panPartStart +12, nVertices +20,
// padfX +24, padfY +28, dfXMin +40, dfYMin +48, dfXMax +72, dfYMax +80). Only what is used is
// declared; this is not the full upstream header.
#pragma once

#ifdef __cplusplus
extern "C" {
#endif

typedef struct SHPInfo *SHPHandle;     // opaque here
typedef struct DBFInfo *DBFHandle;     // opaque here

#define SHPT_NULL    0
#define SHPT_POINT   1
#define SHPT_ARC     3
#define SHPT_POLYGON 5

typedef struct
{
    int nSHPType;
    int nShapeId;
    int nParts;
    int *panPartStart;
    int *panPartType;
    int nVertices;
    double *padfX;
    double *padfY;
    double *padfZ;
    double *padfM;
    double dfXMin;
    double dfYMin;
    double dfZMin;
    double dfMMin;
    double dfXMax;
    double dfYMax;
    double dfZMax;
    double dfMMax;
} SHPObject;

__declspec(dllimport) SHPHandle SHPOpen(const char *pszShapeFile, const char *pszAccess);
__declspec(dllimport) void SHPClose(SHPHandle hSHP);
__declspec(dllimport) void SHPGetInfo(SHPHandle hSHP, int *pnEntities, int *pnShapeType,
                                      double *padfMinBound, double *padfMaxBound);
__declspec(dllimport) SHPObject *SHPReadObject(SHPHandle hSHP, int iShape);
__declspec(dllimport) void SHPDestroyObject(SHPObject *psObject);
__declspec(dllimport) const char *SHPTypeName(int nSHPType);

__declspec(dllimport) DBFHandle DBFOpen(const char *pszDBFFile, const char *pszAccess);
__declspec(dllimport) void DBFClose(DBFHandle hDBF);
__declspec(dllimport) const char *DBFReadStringAttribute(DBFHandle hDBF, int iShape, int iField);

#ifdef __cplusplus
}
#endif
