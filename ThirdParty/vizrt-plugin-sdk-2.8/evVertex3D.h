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

#if ! defined( EV_VERTEX3D_H )
#define EV_VERTEX3D_H

#include "evVertex2D.h"

#include <ctype.h>

// ---------------------------------------------------------------------
// forward decls
// ---------------------------------------------------------------------
class evMatrix;




//========================================================
// class evVertex3D
//
// a class for 3D vertex operations
//========================================================

class evVertex3D : public evVertex2D
{
public:
    float z;
        
    // constructors
    evVertex3D() : evVertex2D()                                 { z = 0.0F; }
    evVertex3D(float _x, float _y, float _z = 0.0F):evVertex2D(_x,_y)   { z = _z; }
    evVertex3D(const evVertex3D &src) : evVertex2D()            { set (src.get_x(), src.get_y(), src.get_z()); }
    evVertex3D(const evVertex2D &src) : evVertex2D(src)         { z = 0.0F; }
    ~evVertex3D() {};
    
    // mathematical operators
    evVertex3D operator-() const;
    evVertex3D operator+(const evVertex3D &c) const;
    const evVertex3D& operator+=(const evVertex3D &c);

    evVertex3D operator-(const evVertex3D &c) const;
    const evVertex3D& operator-=(const evVertex3D &c);

    evVertex3D operator/(float v) const;
    const evVertex3D& operator/=(float v);

    evVertex3D operator*(float v) const;
    const evVertex3D& operator*=(float v);
    
    // dot product
    float operator*(const evVertex3D &c) const;
    
    // comparison operators
    bool operator==(const evVertex3D& v) const                  { return z == v.get_z() && evVertex2D::operator==(v); }
    bool operator!=(const evVertex3D& v) const                  { return !operator==(v); }

    // assignment operators
    const evVertex3D& operator=(const evVertex3D &c);
    const evVertex3D& operator=(evVertex3D *c);
    const evVertex3D& operator=(const evVertex2D &c);
    const evVertex3D& operator*=(const evMatrix& m);

    // set routines
    void  set(float vx, float vy, float vz)                     { evVertex2D::set(vx, vy); z = vz; }
    void  set_z(float value)                                    { z = value; }
    void  add_z(float value)                                    { z += value; }
    float get_z() const                                         { return z; }

    // projection
    bool project(const evMatrix& view_mat, const evMatrix& proj_mat, int x, int y, int width, int height);
    bool project(const evMatrix& mat, int w_halfwidth, int w_halfheight);
    void unproject(const evMatrix& view, const evMatrix& proj, int w_x, int w_y, int w_width, int w_height);
    bool unproject(const evMatrix& view, const evMatrix& proj, int w_x, int w_y, int w_width, int w_height,
        evVertex3D vPlane1, evVertex3D vPlane2, evVertex3D vPlane3);

    // calc distances to lines/planes
    // usage: result = vertex.distance_to_{plane[_signed]/line}(param1, param2)
    float distance_to_plane(const evVertex3D& plane_normal, const evVertex3D& plane_vertex);
    float distance_to_plane_signed(const evVertex3D& plane_normal, const evVertex3D& plane_vertex);
    float distance_to_line(const evVertex3D& v1, const evVertex3D& v2);

    // returns x and y rotation of the vertex
    void  get_rotations(float& xrot, float& yrot);

    // length
    float len() const       { return sqrtf(len2()); };
    float len2() const      { return get_x()*get_x() + get_y()*get_y() + z*z; };
    float normalize();

    const evVertex3D& rotR90(unsigned char axis)        { float f;
                                                            switch(toupper(axis)) {
                                                            case 'X': f=y;y=-z;z=f;break;
                                                            case 'Y': f=x;x=-z;z=f;break;
                                                            case 'Z': f=x;x=-y;y=f;break;
                                                            }
                                                            return *this;
                                                        }
    const evVertex3D& rotL90(unsigned char axis)        {   float f;
                                                            switch(toupper(axis)) {
                                                            case 'X': f=z;z=-y;y=f;break;
                                                            case 'Y': f=z;z=-x;x=f;break;
                                                            case 'Z': f=y;y=-x;x=f;break;
                                                            }
                                                            return *this;
                                                        }

    // cross product
    evVertex3D cross(const evVertex3D&, const evVertex3D&);
    
    // calcs center of triangle
    // usage result = triangle_center(A, B, C)
    evVertex3D triangle_center(const evVertex3D&, const evVertex3D&, const evVertex3D&);
    float triangle_area(const evVertex3D&, const evVertex3D&, const evVertex3D&);
    float Det(const evVertex3D& v1, const evVertex3D& v2, const evVertex3D& v3);
    evVertex3D Intersection(const evVertex3D& p1, const evVertex3D& v1, const evVertex3D& p2, const evVertex3D& v2);

    evVertex3D Intersect_Plane_with_Line(const evVertex3D& plane_point, 
                          const evVertex3D& plane_normal, 
                          const evVertex3D& line_point, 
                          const evVertex3D& line_direction);

    friend bool Intersection_2D(const evVertex3D& a1, const evVertex3D& a2, const evVertex3D& b1, const evVertex3D& b2, evVertex3D& result);
    
    friend bool point_inside_polygon_2D(int nv, const evVertex3D* v, const evVertex3D& p);
    friend bool point_inside_polygon_xz(int nv, const evVertex3D* v, const evVertex3D& p);

    float Angle_between_Vertices(const evVertex3D&, const evVertex3D&);
    
    // where is the point on my line (A to B) which is closest to point (C)
    evVertex3D Point_to_Line(const evVertex3D& A, const evVertex3D& B, const evVertex3D& C);
    
    // mirror a point (C) on a line (A to B) in space
    evVertex3D Mirror_on_Line(const evVertex3D& A, const evVertex3D& B, const evVertex3D& C);
    void face_output_normal(const evVertex3D& v1, const evVertex3D& v2, const evVertex3D& v3);
    void PlaneRotations(const evVertex3D& v3dA, const evVertex3D& v3dB, const evVertex3D& v3dC);

    void get_rotations_for_pathtracking(float & xrot, float & yrot, float fResolution = 0.00001);
};

bool Intersection_2D(const evVertex3D& a1, const evVertex3D& a2, const evVertex3D& b1, const evVertex3D& b2, evVertex3D& result);
bool IsCCWxz (int nPoints, const evVertex3D* pv3D);
bool point_inside_polygon_2D(int nv, const evVertex3D* v, const evVertex3D& p);
bool point_inside_polygon_xz(int nv, const evVertex3D* v, const evVertex3D& p);




// angle between two Vertices (returning Angle in !!!rad!!!)
inline float Angle_between_Vertices(const evVertex3D& v1, const evVertex3D& v2)
{
    // calclulate the angle between the two vertices
    float pre_acos = (v1.get_x()*v2.get_x() + 
                    v1.get_y()*v2.get_y() + 
                    v1.get_z()*v2.get_z()) / sqrtf(v1.len2() * v2.len2());

    // sometimes the pre_acos is too high or too low because of rounding
    if (pre_acos > 1.0)
        pre_acos = 1.0;
    else if (pre_acos < -1.0)
        pre_acos = -1.0;
    return facos(pre_acos);
}

inline evVertex3D Point_to_Line(const evVertex3D& A, const evVertex3D& B, const evVertex3D& C)
{
    evVertex3D tmp = C;
    float distance_to_c = tmp.distance_to_line(A, B);
    
    // the point is on the line, so return C
    if (distance_to_c == 0.0)
        return C;
    
    evVertex3D a_b = B - A;
    evVertex3D a_c = C - A;
    
    float angle = Angle_between_Vertices(a_c, a_b);

    float length_on_a_c = a_c.len() * sinf((float)M_PI1_2 - angle);
    
    a_b.normalize();
    return A + a_b * length_on_a_c;
}

inline float DistanceToLine(const evVertex3D& v3dA, const evVertex3D& v3dB, const evVertex3D& v3dC)
{
    evVertex3D v3dD = (v3dB - v3dA)/2.;
    evVertex3D v3dLine = v3dA;
    evVertex3D v3dDist;
    double fDistOld;
    double fDist;
    v3dDist = v3dLine - v3dC;
    fDistOld = v3dDist.len();
    bool bSolve = true;
    while (bSolve) {
        v3dLine += v3dD;
        v3dDist = v3dLine - v3dC;
        fDist = v3dDist.len();
        bSolve = fabs(fDist-fDistOld) > FLT_EPSILON;
        if (fDist > fDistOld) {
            v3dD *= -0.5;
        }
        fDistOld = fDist;
    }
    return (float)fDist;
}



#endif // EV_VERTEX3D_H
