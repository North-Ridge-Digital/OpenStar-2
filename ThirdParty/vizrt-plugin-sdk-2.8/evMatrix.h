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

#if ! defined( EV_MATRIX_H )
#define EV_MATRIX_H



// ---------------------------------------------------------------------
// forward decls
// ---------------------------------------------------------------------
class evVertex3D;


//=========================================================================
// evMatrix class
//
// a class for matrix operations
//=========================================================================
 
class evMatrix
{
    float mat[16];

    friend class evVertex3D;

public:
    // constructors
    evMatrix();
    evMatrix(const float *m);
    evMatrix(const evMatrix& rm);
    ~evMatrix() {};

    // init functions
    const evMatrix& load_identity();

    // assignment operators
    const evMatrix &operator=(const evMatrix &mat);
    const evMatrix &operator=(const float* );

    // comparison operators
    bool operator==(const evMatrix &mat) const;
    bool operator!=(const evMatrix &mat) const;

    // multiplication operator
    const evMatrix &operator*=(const evMatrix &mat);
    const evMatrix &operator/=(const evMatrix &mat);

    // conversion functions
    void create_double(double* m) const;

    const float& operator[](int index) const{ return mat[index]; }
    float& operator[](int index)            { return mat[index]; }

    operator const float*() const           { return mat; }
    const float* read() const           { return mat; }

    // projection calls
    void perspective(float fov, float aspect, float fNear, float fFar);
    void ortho(float left, float right, float bottom, float top, float fNear, float fFar);
    void frustum(float left, float right, float bottom, float top, float fNear, float fFar);

    // OpenGL-style transformations using evVertex3D
    void translate(const evVertex3D& v);
    void rotate(const float angle, const evVertex3D& v);
    void scale(const evVertex3D& v);

    // OpenGL-style transformations
    void translate(float x, float y, float z);
    void rotate(float angle, float x, float y, float z);
    void scale(float x, float y, float z);
    void scale(const float scale, float x, float y, float z);

    // rotation around main axis
    void rotate_x(float angle);
    void rotate_y(float angle);
    void rotate_z(float angle);

    // rotation around all three axes
    void rotate(const evVertex3D& v);

    // extraction functions
    void get_rotation(float&x, float&y, float& z) const;
    void get_rotation(evVertex3D& v) const;

    void get_scaling(float&x, float&y, float& z) const;
    void get_scaling(evVertex3D& v) const;

    // get_scaling2 returns the square amount of the scaling
    void get_scaling2(float&x, float&y, float& z) const;
    void get_scaling2(evVertex3D& v) const;

    void get_translation(float& x, float& y, float& z) const;
    void get_translation(evVertex3D& v) const;
    static bool SolveGauss(double* fMatrix, double* fVector, int iNoEle);
    static bool Gauss(double *dMatIn, double* dVecIn, int nElem, double *dVecOut);
    bool get_rotation_inxyz(float&x1, float&y1, float& z1, float& x2, float &y2, float &z2) const;
    int get_rotation_inxyz(evVertex3D v3dRotations[4]) const;
    bool get_rotation_inzyx(float&x1, float&y1, float& z1, float& x2, float &y2, float &z2) const;
    bool GetTransform(const evVertex3D v3dOriginal[4], const evVertex3D v3dTransformed[4]);
    //! get a 3x3 submatrix from this (required by inverse)
    evMatrix get_submatrix3x3(int i, int j) const;
    //! calculate the determinate
    float get_determinante() const;
    //! calculate the determinate of 3x3 matrix 
    float get_determinante3x3() const;
    //! inverse the matrix
    bool inverse();
    //! transpose the matrix
    void transpose();
};

#endif // EV_MATRIX_H
