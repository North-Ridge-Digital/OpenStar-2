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


/*********************************************************************
    Rhapsody    : 2.3 
    Login       : GLA
    Component   : DefaultComponent 
    Configuration   : DefaultConfig
    Model Element   : evPyramid
//! Generated Date  : Mon, 30, Jul 2001  
********************************************************************/

#ifndef evPyramid_H 
#define evPyramid_H 

#include "evMatrix.h"
#include "evVertex3D.h"

// ---------------------------------------------------------------------
// forward decls
// ---------------------------------------------------------------------




// #include "evMath.h"
//----------------------------------------------------------------------------
// evPyramid.h                                                                  
//----------------------------------------------------------------------------

//## class evPyramid 
//! a pyramid with a triangular base
/*! the pyramid is defined with the top at 0,0,0 and a triangular base.
    the rays emitting from the top to the corner nodes of the base are defined by their tilt and pan angles.
    the triangular base itself is defined by its side lengths, or a tripplet of 3d coordinates from the original
    geometry.
    if a vertex triplet and a transformation matrix are supplied the deviation of the solved triangles can
    be calculated. 
    you can employ this information to use an iterative approch to minimize measurement inacc. (see evCalibration)
*/
    
class evPyramid  {

////    User implicit entries     ////
public :
    
    
    // Constructors and destructors:
    evPyramid();
    evPyramid(double  dPanA, double  dTiltA, double  dPanB, double  dTiltB, double  dPanC, double  dTiltC,
        const evVertex3D&  v3dA, const evVertex3D&  v3dB, const evVertex3D&  v3dC);
    evPyramid(double  dPanA, double  dTiltA, double  dPanB, double  dTiltB, double  dPanC, double  dTiltC, double  dA, double  dB, double  dC);
    ~evPyramid();

////    User explicit entries     ////
public :
    // Attribute accessors and mutators:
    
    //! set the properties of the pyramid
    /*! the pyramid is described by the tilt and pan angles of the rays emitting from 0,0,0
        and the vertices of the base triangle. these vertices are describe part of the geometry
        you want to transform into world coordinate space. they will be used to calculate the side lengths.
        vertices and a transformation matrix are nec. to get the deviation from the original geometry.
    */
    void SetProperties(double  dPanA, double  dTiltA, double  dPanB, double  dTiltB, double  dPanC, double  dTiltC,
        const evVertex3D&  v3dA, const evVertex3D&  v3dB, const evVertex3D&  v3dC);
    //! set the properties of the pyramid
    /*! the pyramid is described by the tilt and pan angles of the rays emitting from 0,0,0
        and the side lengths of the base triangle. ray a hits the corner of the triangle with the opening angle alpha.
        side lenghts a is the opposite site. meaning its enclosed between the rays b and c. the same applies
        for side lengths b and c respectively.
    */
    void SetProperties(double  dPanA, double  dTiltA, double  dPanB, double  dTiltB, double  dPanC, double  dTiltC, double  dA, double  dB, double  dC);
    //! set the pan and tilt angle the three rays emitting from the top of pyramid 0,0,0
    void SetRayAngles(double  dPanA, double  dTiltA, double  dPanB, double  dTiltB, double  dPanC, double  dTiltC);
    //! set the base triangle side lengths (see set properties for a description)
    void SetBaseSides(double  dA, double dB, double dC);
    //! set the vertices of the base triangles. 
    void SetBaseVertices(const evVertex3D&  v3dA, const evVertex3D&  v3dB, const evVertex3D&  v3dC);
    //! get the nr of solutions for the given pyramid. up to 8.
    int GetNrOfSolutions();
    //! set the solution. range 0 to NrOfSolutions -1
    void SetSolution(int iSolution) {m_iSolution = iSolution;} ;
    //! increment the solution, set to 0 if the maximum was reached
    int IncrementSolution();
    //! return the current solution
    int GetSolution() const {return m_iSolution;};
    //! set a transformation matrix, which will be applied to the solution vertices in order to calc. the deviation
    void SetMatrix(const evMatrix& matTrans) {m_matTrans = matTrans; m_bMatrix = true; } ;
    //! get the ray lengths of iSolution set by SetSolution
    bool GetRays(double dRays[3]);
    //! get the ray lengths specifying a solution explicitely
    bool GetRays(double dRays[3], int iSolution);
    //! get a single ray length from the curr. solution. 0 gets the ray lengths to point a, 1 to b and 2 to c.
    double GetRay(int iRay) const;
    //! get single ray length specifying a solution explicitely
    double GetRay(int iRay, int iSolution) const;
    //! get the world coordinates pointed to by ray
    evVertex3D GetWorldCoor(int iRay) const;
    //! set new world coordinates averaged by an external procedure
    void SetWorldAv(int iRay, const evVertex3D& v3dWorldAv) {m_v3dWorldAv[iRay] = v3dWorldAv;};
    //! calculate the origin in world coordinates
    void CalculateOrigin();
    //! return the calculated origin in world coordinates
    evVertex3D GetOrigin();
    //! set a new origin in world coordinates
    void SetOrigin(const evVertex3D& v3dOrigin) {m_v3dOrigin = v3dOrigin; m_bOrigin = true;};
    //! calculate the object rotations
    void CalculateRotations();
    //! return the number of available rotations
    int GetNrOfRotations();
    //! return the rotations specified by iRot
    evVertex3D GetRotations(int iRot);
    //! get the deviation between the original vertices of the base and the vertices of the current solution transfromed by matrix
    double GetDeviation() const;
    //! set the best matching solution index
    void SetBestMatch() {m_iBestMatch = m_iSolution;};
    //! tell evPyramid to use the best match for subsequent calculations
    void UseBestMatch() {m_iSolution = m_iBestMatch;};
    // the match criteria for the solution
    static const double MATCH_CRITERIA;


protected :
    
    double m_dTiltA;
    double m_dTiltB;
    double m_dTiltC;
    double m_dPanA;
    double m_dPanB;
    double m_dPanC;
    bool m_bAngles;
    
    evVertex3D m_v3dA;
    evVertex3D m_v3dB;
    evVertex3D m_v3dC;
    bool m_bVertices;
    
    
    double m_dA;
    double m_dB;
    double m_dC;
    bool m_bLengths;

    evMatrix m_matTrans;
    bool m_bMatrix;
    
    
    int m_nSolutions;
    int m_iBestMatch;
    int m_iSolution;
    evVertex3D m_v3dWorld[3][8];
    double m_dRayLen[3][8];
    evVertex3D m_v3dOrigin;
    bool m_bOrigin;
//  evVertex3D m_v3dTopWorld;
    evVertex3D m_v3dRotations[4];
    int m_nRotations;
    evVertex3D m_v3dWorldAv[3];


    evMatrix m_matRayA;
    evMatrix m_matRayB;
    evMatrix m_matRayC;
    double m_dCosA;
    double m_dCosB;
    double m_dCosC;

    double GetAFromRaysBC(double dRayB, double dRayC) const;
    double GetRayUsingCosRule(double dRayA, double dCos, double dA, double dSign) const;

    bool SolveInRange(double dRayAFrom, double dRayATo,
                 double dRayBSign, double dRayCSign,
                 double &dRayA, double &dRayB, double &dRayC);

private :
    
};


#endif  

