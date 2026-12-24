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

#if ! defined( EV_PLUGIN_MATH_H )
#define EV_PLUGIN_MATH_H

// #include "evPlugin_BASE.h"


// ---------------------------------------------------------------------
// forward decls
// ---------------------------------------------------------------------


// ---------------------------------------------------------------------
//  
// ---------------------------------------------------------------------



#include "math.h"
#include <float.h>
//#include <stdio.h>
//#include <string.h>
//#include <ctype.h>
//#include <stdlib.h>


#define MAXSPLCOMP 3

#ifndef M_PI
    #define M_PI                3.141592653589793238462643383279502884197169399375105820974944592308
#endif

#ifndef M_PI1_2
    #define M_PI1_2             (M_PI/2.0)
#endif

#ifndef RAD
    #define RAD_FACTOR          (M_PI/180.0)
    #define DEG_FACTOR          (180.0/M_PI)
    #define RAD(x)              (RAD_FACTOR * (x))
    #define GRAD(x)             (DEG_FACTOR * (x))
    #define DEG(x)              (DEG_FACTOR * (x))
#endif







#ifdef _WINNT

inline float fsqrt( float x )               { return sqrtf( x ); }
inline float ftan( float x )                { return tanf( x ); }
inline float fatan2( float y, float x )     { return atan2f( y, x ); }
inline float fsin( float x )                { return sinf( x ); }
inline float fcos( float x )                { return cosf( x ); }
inline float facos( float x )               { return acosf( x ); }
inline float fasin( float x )               { return asinf( x ); }
inline float ffloor( float x )              { return floorf( x ); }
inline float fceil( float x )               { return ceilf( x ); }
inline float fatan( float x )               { return atanf( x ); }
inline float fexp( float x )                { return expf( x ); }

#endif // _WINNT



#ifdef _LINUX
#define fsqrt(x) sqrt(x)
#define facos(x) acos(x)
#define ftan(x) tan(x)
#define fcos(x) cos(x)
#define fsin(x) sin(x)
#define fatan2(x,y) atan2(x,y)
#define fasin(x) asin(x)
#define ffloor(x) floor(x)
#define fatan(x) atan(x)
#define fexp(x) exp(x)
#define fceil   (float)ceil


#ifndef max
#define max(a,b) (a>b?a:b)
#endif //max

#ifndef min
#define min(a,b) (a<b?a:b)
#endif //min

#endif // _LINUX

// ---------------------------------------------------------------------
// forward decls
// ---------------------------------------------------------------------
// class evMatrix;
class evVertex3D;



//=========================================================================
// evSolve/evSolveSimple
//
// a procedure that provides an algorithm for deriving the position of a
// triangle in 3d space from the pan and tilt angles of its vertices.
//=========================================================================

/*
 * the parameters are as follows:
 *
 * int evSolve:
 *   return value is the number of different possibilities that were found (up to eight)
 *   in most cases you will only get one result.
 *
 * double pan{A/B/C}, double tilt{A/B/C}:
 *   pan and tilt values of the three corner points (A, B, C) of the measured triangle
 *
 * double a, b, c:
 *   distances between the three points A, B and C, where a = B->C, b = A->C and c = A->B
 *
 * evVertex3D A[8], B[8], C[8]:
 *   possible resulting corner points (up to eight vertices per point are possible)
 *
 * double l{a/b/c}res[8]:
 *   the resulting distances between the three corner points (as above: lAres[x] = B->C and
 *   so on). if you have more than one possible result, you can use these values to decide
 *   which one of the result you take.
 *
 */

int evSolve(double panA, double tiltA,
            double panB, double tiltB,
            double panC, double tiltC,
            double a, double b, double c,
            evVertex3D A[8],evVertex3D B[8],evVertex3D C[8],
            double lares[8], double lbres[8], double lcres[8]);
            
/*
 * the following function uses evSolve to find the position of a rectangle in 3D space.
 * it returns only one result. there are two versions which differ in number of parameters.
 * the first one assumes a rectangle where all angles are 90 degrees and needs only
 * width (lenAB) and height (lenBC), the second one needs all four lenghts plus one of the
 * diagonals (lenAC).
 *
 */
 
int evSolveRect(double panA,  double panB,  double panC,  double panD,
                double tiltA, double tiltB, double tiltC, double tiltD,
                double lenAB, double lenBC,
                evVertex3D &A, evVertex3D &B, evVertex3D &C, evVertex3D &D);
                
int evSolveRect(double panA,  double panB,  double panC,  double panD,
                double tiltA, double tiltB, double tiltC, double tiltD,
                double lenAB, double lenBC, double lenCD, double lenDA, double lenAC,
                evVertex3D &A, evVertex3D &B, evVertex3D &C, evVertex3D &D);
                
/*
 * please keep in mind: the resulting values are relative to the camera position (0|0|0).
 * if your camera is on a different position, simply translate the resulting vertices so that
 * the origin of your geometry's coordinate system fits the one of the camera.
 *
 */
    


inline float angle_from_sincos(float sinp, float cosp)
{
    float phi;
    // sin ranges from -1. to 1.
    if (sinp > 1.) sinp = 1.;
    if (sinp < -1.) sinp = -1.;
    if (sinp > -FLT_EPSILON && sinp < FLT_EPSILON) {
        // sin close to zero
        if (cosp < 0.)  phi = (float)M_PI; // quad. 2 or 3
        else phi = 0.; // quad 1 or 4
    }
    else if (cosp < 0.) 
        phi = (float)(M_PI - asin(sinp)); // quad 2 or 3
    else
        phi = (float)asin(sinp); // quad 1 or 4
    return phi;
}

inline double angle_from_sincos(double sinp, double cosp)
{
    double phi;
    // sin ranges from -1. to 1.

    if (cosp < -1. || cosp > 1.) {
        phi = asin(sinp);
        if (cosp < 0.) phi = M_PI-phi;
    }
    else {
        phi = acos(cosp);
        if (sinp < 0.) phi = -phi;
    }
    return phi;
}

inline void match_angle1_to_angle2(float &angle1, float angle2)
{
    float base = ((int) (angle2/(360.0f)))*360.0f;
    if (angle2-base < angle1-270.)
        base-=360.;
    if (angle2-base > angle1+270.)
        base+=360.;
    angle1 += base;
}


#endif // EV_PLUGIN_MATH_H
