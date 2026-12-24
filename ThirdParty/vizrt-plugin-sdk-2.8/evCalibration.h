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
    Model Element   : evCalibration
//! Generated Date  : Mon, 30, Jul 2001  
********************************************************************/

#ifndef evCalibration_H 
#define evCalibration_H 


#include "evPyramid.h"

#if defined( ENV_CXXSTDLIB )
#include <vector>
typedef std::vector< evPyramid * > PYRAMIDVEC;
typedef std::vector<int> INTVEC;
#else
#include <stl_vector.h>
typedef vector<evPyramid*> PYRAMIDVEC;
typedef vector<int> INTVEC;
#endif

//----------------------------------------------------------------------------
// evCalibration.h                                                                  
//----------------------------------------------------------------------------
//## class evCalPoint
//! evCalPoint contains the camera pan and tilt angles and optionally the world coordinates of the looked at point
class evCalPoint {
public:
    //! default constructor
    evCalPoint();
    // ! constructor with world coordinates and pan and tilt angles supplied
    evCalPoint(const evVertex3D& v3dPos, double dPan, double dTilt)
    {
        m_v3dLocal = v3dPos;
        m_dPan = dPan;
        m_dTilt = dTilt;
    }
    //! constructor with pan and tilt angles
    evCalPoint(double dPan, double dTilt)
    {
        m_dPan = dPan;
        m_dTilt = dTilt;
    }
    ~evCalPoint() {m_vecPyramids.clear();};
    //! set the world coordintes
    void SetWorldCoor(const evVertex3D& v3dWorld) {m_v3dWorld = v3dWorld;};
    //! return the world coordinates
    evVertex3D GetWorldCoor() const {return m_v3dWorld;};
    //! set the local coordinates
    void SetLocalCoor(const evVertex3D& v3dLocal) {m_v3dLocal = v3dLocal;};
    //! return the local coordinates
    evVertex3D GetLocalCoor() const {return m_v3dLocal;};
    //! get the pan angle
    double GetPan() const {return m_dPan;};
    //! get the tilt angle
    double GetTilt() const {return m_dTilt;};
    //! add a pyramid to the list of pyramids involved to calc. this point
    void AddPyramid(evPyramid* pPyramid) {m_vecPyramids.push_back(pPyramid);};
    //! add the ray index for the last pyramid
    void AddRay(int iRay) {m_vecRays.push_back(iRay);};
    //! return the nr of pyramids involved to find a solution for this point
    int GetNrOfPyramids() const {return m_vecPyramids.size();};
    //! return a pyramid from the list pointed to by i
    evPyramid* GetPyramid(int i) {return m_vecPyramids[i];};
    //! return the corresponding ray
    int GetRay(int i) {return m_vecRays[i];};

protected:
    evVertex3D m_v3dLocal;
    evVertex3D m_v3dWorld;
    double m_dPan;
    double m_dTilt;
    PYRAMIDVEC m_vecPyramids;
    INTVEC m_vecRays;
};

#if defined( ENV_CXXSTDLIB )
typedef std::vector<evCalPoint*> CALPOINTVEC;
#else
typedef vector<evCalPoint*> CALPOINTVEC;
#endif

//## class evCalibration
    
class evCalibration  {

public :
    // Constructors and destructors:
    evCalibration();
    ~evCalibration();

public :
    //! add a control point with world coordinates 
    int AddControlPoint(const evVertex3D& v3dPos, double dPan, double dTilt);
    //! add a control point where only the pan and tilt angle are known
    int AddControlPoint(double dPan, double dTilt);
    //! define a triangular face with the indices iA, iB and iC beeing valid control points
    /*! define a triangular face of the object, which needs to be calibrated.
        this face will be used as the triangular base for a pyramid (evPyramid)
        at least two such faces must be present for the calibration to work
        attention!! use this method only if the world coordinates of the control points are known.
    */
    int DefineFace(int iA, int iB, int iC);
    //! define a triangular face with side lengths. dA is the length opposite angle A
    /*! define a triangular face of the object, which needs to be calibrated.
        this face will be used as the triangular base for a pyramid (evPyramid)
        at least two such faces must be present for the calibration to work
    */
    int DefineFace(int iA, double dA, int iB, double dB, int iC, double dC);
    //! try to solve the calibration
    bool Solve();
    //! return the origin of the structure. this value can only be retrieved if the world coordinates are know
    evVertex3D GetOrigin() const {return m_v3dOrigin;};
    //! return the rotations of the structure. this value can only be retrieved if the world coordinates are know
    evVertex3D GetRotations() const {return m_v3dRotations;};

protected:
    // Attributes
    PYRAMIDVEC m_vecPyramids;
    CALPOINTVEC m_vecPoints;
    bool m_bSolved;
    bool m_bVertices;
    evVertex3D m_v3dOrigin;
    evVertex3D m_v3dRotations;
    
};


#endif  
