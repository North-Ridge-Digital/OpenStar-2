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

#if ! defined( EV_VERTEX2D_H )
#define EV_VERTEX2D_H

// #include "evVertex2D.h"
#include "evPlugin_MATH.h"

// ---------------------------------------------------------------------
// forward decls
// ---------------------------------------------------------------------
class evVertex3D;

//====================================================
// class evVertex2D
//
// a class for 2D vertex operations
// base class of class evVertex3D
//====================================================

class evVertex2D
{
public:
    float x;
    float y;
    
    //constructors
    evVertex2D()                        { x = y = 0; }
    evVertex2D(float _x, float _y)      { x = _x; y = _y; }
    evVertex2D(long _x, long _y)        { x = (float)_x; y = (float)_y; }
    evVertex2D(int _x, int _y)          { x = (float)_x; y = (float)_y; }
    evVertex2D(short _x, short _y)      { x = (float)_x; y = (float)_y; }
    evVertex2D(const evVertex2D& source)  { x = source.x; y = source.y; }
    ~evVertex2D() {};

    // add/substract operators
    evVertex2D operator-(const evVertex2D &source) const    {return evVertex2D(x-source.x, y-source.y);}
    const evVertex2D& operator-=(const evVertex2D &c);
    evVertex2D operator+(const evVertex2D &source) const    {return evVertex2D(x+source.x, y+source.y);}
    const evVertex2D& operator+=(const evVertex2D &c);

    // assignment operators
    const evVertex2D& operator=(const evVertex2D &c);
    const evVertex2D& operator=(const evVertex3D &c);

    // comparison operators
    inline bool operator==(const evVertex2D& v) const   { return get_x() == v.get_x() && get_y() == v.get_y(); }
    bool operator!=(const evVertex2D& v) const      { return !operator==(v); }
    
    // calc distance from a vertex to a line
    // usage:
    // result = vertex.distance_to_line(line_point_a, linepoint_b)
    inline float distance_to_line(const evVertex2D& v1, const evVertex2D& v2) const;

    // set and get routines
    void  set(float vx, float vy)   { x = vx; y = vy; }; 
    void  set_x(float value)        { x = value; };
    void  set_y(float value)        { y = value; };
    void  add_x(float value)        { x += value; };
    void  add_y(float value)        { y += value; };
    float get_x() const             { return x; };
    float get_y() const             { return y; };
    const float *get_p() const      { return &x; };
    float *get_p()                  { return &x; };

    bool valid() const      { return x == FLT_MIN ? false : true; }
    float len() const       { return sqrtf(x*x + y*y); };
    float normalize();
};


float Angle_between_Vertices(evVertex2D& v1, evVertex2D& v2);
evVertex2D Point_to_Line(const evVertex2D& A, const evVertex2D& B, const evVertex2D& C);
evVertex2D Mirror_on_Line(const evVertex2D& vLineFrom, const evVertex2D& vLineTo, const evVertex2D& vPoint);
bool IsCCW (int nPoints, const evVertex2D* pv2d);

#endif // EV_VERTEX2D_H
