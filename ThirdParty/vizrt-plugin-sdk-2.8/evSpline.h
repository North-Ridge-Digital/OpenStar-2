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

#if ! defined( EV_SPLINE_H )
#define EV_SPLINE_H

// #include "evVertex2D.h"
#include "evPlugin_MATH.h"

// ---------------------------------------------------------------------
// forward decls
// ---------------------------------------------------------------------
class evVertex3D;

// needed for evSpline
typedef struct tagSplNode
{
    double xyz[MAXSPLCOMP];
    double b[MAXSPLCOMP];
    double c[MAXSPLCOMP];
    double d[MAXSPLCOMP];
    double Length;
} TSplNode;
typedef TSplNode* PSplNode;



//=========================================================================
// evSpline object
//
// a simple 3d spline class.
//=========================================================================

class evSpline
{
public:
    evSpline();
    ~evSpline();
    void add(double x, double y, double z);    // adds a new point
    int calculate(void );                      // calculates the spline

    void set_tol(double tol);                   // sets tolerance
    evVertex3D coordinates(double length);     // gets 3d coordinates of the point at a specific spline length
    int find(double x, double y, double z);    // finds length of point x|y|z
    void clear(void);                          // clears all points of spline
    
    double get_length() { return length; };     // returns length of spline
    double get_length(int iNode); 
    //! extend the spline by front and back (length)
    int extend(double front, double back);    
    //! get an interval for drawing straight lines
    /*! if straight lines are drawn at this interval, it
       is guaranteed, that the distance between any given point
       on the lines and the corresponding point on the spline
       doesn't exceed threshold
    */
    double get_interval(double threshold);

    void *PNodes;

private:    
    PSplNode Node;
    PSplNode Nd1;
    PSplNode Nd2;
    double Tolerance;
    int nComp;
    double length;
};

#endif // EV_SPLINE_H
