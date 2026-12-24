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

#ifndef __EV_GEOM_H__
#define __EV_GEOM_H__

#ifndef __EV_COMMON_H__
    /* evCommon.h must be included first ! */
    #include "evCommon.h"
#endif

#define EV_TRIANGLES        1
#define EV_TRIANGLE_MESH    2
#define EV_SIMPLE_POLYGON   3
#define EV_COMPLEX_POLYGON  4

#define EV_TRIANGLE_STRIP   1
#define EV_TRIANGLE_FAN     2

#ifdef __cplusplus
extern "C" {
#endif

/*=========================================================================

  evNewGeom

  evNewGeom creates a new geometry object. It returns true if
  the creation was successful, false if not.

  name  the name of the geometry

  type  face type as follows:

        EV_TRIANGLES        ... each face is a triangle
                    (good performace during 
                    animation and drawing)

        EV_TRIANGLE_MESH    ... each face is a triangle strip/fan
                    (highest performance during
                    animation and drawing)

        EV_SIMPLE_POLYGON   ... each face is a convex polygon
                    (acceptable performance,
                    perfect for vertex colors)

        EV_COMPLEX_POLYGON  ... each face is a complex polygon;
                    very complex geometries possible
                    (good drawing performance,
                    significant calculation effort 
                    during build-up, therefore slow
                    if animated) 
                    

  normals   each vertex has its own normal

  texcoord  each vertex has its own texture coordinate

  colors    each vertex has its own color (use with care, slow)


  CAUTION:
  --------
  Within an object, all faces and vertices have the same type. There is no
  possibility to change the face or vertex type within the same object
  (this restriction is related to performance and memory fragmentation issues).

=========================================================================*/
PLUGIN_EXTERN bool evNewGeom(const char *name, int type, bool normals, bool texcoord, bool colors);



/*=========================================================================

  evEndGeom

  evEndGeom ends the definition of a geometry object created with 
  evNewGeom. It performs necessary optimizations and prepares the
  geometry for rendering. The function returns true if successful,
  false otherwise.

=========================================================================*/
PLUGIN_EXTERN bool evEndGeom();



/*=========================================================================

  evNewMesh

  evNewMesh creates a new triangle strip or mesh. 
  It defines a connected group of triangles, where N-2 triangles 
  are drawn.
  
  type  EV_TRIANGLE_STRIP   

        For odd n, vertices n, n+1, and n+2 define triangle n.  
        For even n, vertices n+1, n, and n+2 define triangle n.

        EV_TRIANGLE_FAN

        Vertices 1, n+1, and n+2 define triangle n.  
        

  The function returns true if the creation was successful, false if not.

  CAUTION: use only if face type is EV_SIMPLE_POLYGON or 
         EV_COMPLEX_POLYGON, otherwise it will fail

=========================================================================*/
PLUGIN_EXTERN bool evNewMesh(int type);



/*=========================================================================

  evNewPolygon

  evNewPolygon creates a new polygon. If face type is EV_SIMPLE_POLYGON
  each polygon is independent and must be convex. If face type is 
  EV_COMPLEX_POLYGON, a polygon located inside another polygon defines 
  a hole. Additionally each polygon may be nonconvex.
  The function returns true if the creation was successful, false if not.

  CAUTION: use only if face type is EV_SIMPLE_POLYGON or 
         EV_COMPLEX_POLYGON, otherwise it will fail

=========================================================================*/
PLUGIN_EXTERN bool evNewPolygon();



/*=========================================================================

  evNewPolygon

  evNewOutline creates a new outline for an object. 
  The function returns true if the creation was successful, false if not.

=========================================================================*/
PLUGIN_EXTERN bool evNewOutline();



/*=========================================================================

  evVertex

  evVertex creates a new vertex. 

  vertex    points to an array of three floating point numbers
        defining the x, y and z coordinate of the vertex.

=========================================================================*/
PLUGIN_EXTERN int evVertexP(float* vertex);
PLUGIN_EXTERN int evVertex(float x, float y, float z);



/*=========================================================================

  evNormal

  evNormal defines the current normal. 

  normal    points to an array of three floating point numbers
        defining the x, y and z coordinate of the normal.

  CAUTION:  must be called before the corresponding evVertexIndex.
        If not called before evVertexIndex, the current normal
        is used for the defined vertex
        If the object can not hold normals, it is ignored.

=========================================================================*/
PLUGIN_EXTERN void evNormalP(float* normal);
PLUGIN_EXTERN void evNormal(float x, float y, float z);



/*=========================================================================

  evTexCoord

  evTexCoord defines the current texture coordinate. 

  texcoord  points to an array of two floating point numbers
        defining the s and t value of the texture coordinate.

  CAUTION:  must be called before the corresponding evVertexIndex.
        If not called before evVertexIndex, the current coordinate
        is used for the defined vertex
        If the object can not hold texture vertices, it is ignored.

=========================================================================*/
PLUGIN_EXTERN void evTexCoordP(float* texcoord);
PLUGIN_EXTERN void evTexCoord(float x, float y);



/*=========================================================================

  evColor

  evColor defines the current color. 

  color unsigned long defining the RGBA value of the color

  CAUTION:  must be called before the corresponding evVertexIndex.
        If not called before evVertexIndex, the current color
        is used for the defined vertex
        If the object can not hold vertex colors, it is ignored.

=========================================================================*/
PLUGIN_EXTERN void evColor(unsigned long color);



#ifdef __cplusplus
}
#endif

#endif // __EV_GEOM_H__
