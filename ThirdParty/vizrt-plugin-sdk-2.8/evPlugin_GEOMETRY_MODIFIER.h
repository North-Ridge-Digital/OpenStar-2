/*! @file
    @brief this file is part of the viz pluginlib.
 */

/* ============================================================================= *
 *                                                                               *
 *  Copyright 2006 PEAK software technologies GmbH                               *
 *  All Rights Reserved.                                                         *
 *                                                                               *
 *  This is PROPRIETARY SOURCE CODE of PEAK software technologies GmbH;          *
 *  the contents of this file may not be disclosed to third parties, copied or   *
 *  duplicated in any form, in whole or in part, without the prior written       *
 *  permission of PEAK software technologies GmbH                                *
 *                                                                               *
 * ============================================================================= */

/*  CAUTION: 
 *  --------
 *  This file contains no user-modifiable data
 *  Under no circumstances change anything in this file without an
 *  explicit order from an employee of PEAK software technologies GmbH
 *
 */

#if ! defined( EV_PLUGIN_GEOMETRY_MODIFIER_H )
#define EV_PLUGIN_GEOMETRY_MODIFIER_H

// ---------------------------------------------------------------------
//  
// ---------------------------------------------------------------------
class GEOMETRY_MODIFIER
{
public:
    GEOMETRY_MODIFIER()
        : object( 0 )
    {}

    void*& getObject() { return object; }

    void geoInit();

    void geoGetInfo(int& numVertices, int& numMeshes, bool& hasNormals, bool& hasTexCoords, bool& hasColors);
    void geoGotoMesh(int nmesh, float*& meshPtr);
    void geoNextMesh(float*& meshPtr);
    void geoGetMeshType(float* meshPtr, int& meshType);
    void geoGetNumMeshVertices(float* meshPtr, int& numVertices);
    void geoGotoVertex(float* meshPtr, int nvertex, float*& vertexPtr);
    void geoNextVertex(float* meshPtr, float*& vertexPtr);

    void geoGetVertex(float* vertexPtr, float& x, float& y, float& z);
    void geoGetVertices(float* vertexPtr, int numVertices, float* vertices);
    void geoSetVertex(float* vertexPtr, float x, float y, float z);
    void geoSetVertices(float* vertexPtr, int numVertices, float* vertices);

    void geoGetNormal(float* vertexPtr, float& x, float& y, float& z);
    void geoGetNormals(float* vertexPtr, int numNormals, float* normals);
    void geoSetNormal(float* vertexPtr, float x, float y, float z);
    void geoSetNormals(float* vertexPtr, int numNormals, float* normals);

    void geoGetTexCoord(float* vertexPtr, float& s, float& t);
    void geoGetTexCoords(float* vertexPtr, int numTexCoords, float* texCoords);
    void geoSetTexCoord(float* vertexPtr, float s, float t);
    void geoSetTexCoords(float* vertexPtr, int numTexCoords, float* texCoords);

    void geoGetColor(float* vertexPtr, unsigned long int& color);
    void geoGetColors(float* vertexPtr, int numColors, unsigned long int* colors);
    void geoSetColor(float* vertexPtr, unsigned long int color);
    void geoSetColors(float* vertexPtr, int numColors, unsigned long int* colors);


protected:         
    void* object;
};


#endif // EV_PLUGIN_GEOMETRY_MODIFIER_H
