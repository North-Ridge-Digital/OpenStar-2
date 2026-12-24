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

#if ! defined( EV_QUATERNION_H )
#define EV_QUATERNION_H

#include "evVertex3D.h"

// ---------------------------------------------------------------------
// forward decls
// ---------------------------------------------------------------------
class evMatrix;
class evVertex3D;


//===========================================================================
// evQuaternion object
//===========================================================================

class evQuaternion
{
public:
    evQuaternion(void)
        {
            x = 0.0;
            y = 0.0;
            z = 0.0;
            w = 1.0;
        }

    evQuaternion(float rx, float ry, float rz)
        {
            set(rx, ry, rz);
        }

    evQuaternion(const evQuaternion& src)
        {
            x = src.x;
            y = src.y;
            z = src.z;
            w = src.w;
        }

    // convert the three angles into matrix and then into quaternion
    void set(float rx, float ry, float rz);

    void set(const evMatrix& mat);


    // set the quaternion with an angle and a vertex    
    void set(const evVertex3D& v, float angle)
        {
            evVertex3D tmp = v;
            w = fcos(angle/2);
            tmp.normalize();
            tmp *= fsin(angle/2);
            x = tmp.get_x();
            y = tmp.get_y();
            z = tmp.get_z();
        }


    // get the tree angles
    void get(float& rx, float& ry, float& rz) const;

    // put the quaternion into the matrix
    void get(evMatrix& matrix) const;

    // interpolate between two quarternions value must be between 0.0 and 1.0
    void interpolate(const evQuaternion& qBegin, const evQuaternion& qEnd, float t, int spin=0);
    void info(void) const;

private:
    void unify(void)
        {
            double length = x*x + y*y + z*z + w*w;
            x /= length;
            y /= length;
            z /= length;
            w /= length;
        }
    double x, y, z, w;
};

#endif // EV_QUATERNION_H

