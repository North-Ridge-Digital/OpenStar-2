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

#if ! defined( EV_PLUGIN_RGBACOLOR_H )
#define EV_PLUGIN_RGBACOLOR_H



// ---------------------------------------------------------------------
// forward decls
// ---------------------------------------------------------------------

#ifdef __cplusplus
extern "C" {
#endif


////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// RGBA colors ...

// typedef unsigned char    uchar;

class RGBAColor
{   // RGBA color class
protected:
    union
    {
        unsigned long m_rgbaValue;
        struct /*_RGBA*/
        {
            unsigned char m_r;  // red
            unsigned char m_g;  // green
            unsigned char m_b;  // blue
            unsigned char m_a;  // alpha
        } /*m_rgba*/;
    };

public:
    // construction
    RGBAColor(unsigned long clrRGBA = 0L)               { m_rgbaValue = clrRGBA; }  // default constructor
    RGBAColor(unsigned char r, unsigned char g, unsigned char b, unsigned char a = 0xff)
        : m_r(r)
        , m_g(g)
        , m_b(b)
        , m_a(a)
    { /*m_rgba.r=r; m_rgba.g=g; m_rgba.b=b; m_rgba.a=a;*/ }

    // data access ...
    void SetRed(unsigned char red)                      { /*m_rgba.*/m_r = red; }
    void SetGreen(unsigned char green)                  { /*m_rgba.*/m_g = green; }
    void SetBlue(unsigned char blue)                    { /*m_rgba.*/m_b = blue; }
    void SetAlpha(unsigned char alpha)                  { /*m_rgba.*/m_a = alpha; }

    void SetRed2(unsigned char red){ 
#if defined (_WINNT) | defined (WIN32)
        SetAlpha(red);
#else
        SetRed(red);
#endif
    }
    void SetGreen2(unsigned char green){
#if defined (_WINNT) | defined (WIN32)
        SetBlue(green);
#else
        SetGreen(green);
#endif
    }

    void SetBlue2(unsigned char blue){
#if defined (_WINNT) | defined (WIN32)
        SetGreen(blue);
#else
        SetBlue(blue);
#endif
    }

    void SetAlpha2(unsigned char alpha){
#if defined (_WINNT) | defined (WIN32)
        SetRed(alpha);
#else
        SetAlpha(alpha);
#endif
    }


    // value setting ...
    unsigned char Red() const                           { return /*m_rgba.*/m_r; }
    unsigned char Green() const                         { return /*m_rgba.*/m_g; }
    unsigned char Blue() const                          { return /*m_rgba.*/m_b; }
    unsigned char Alpha() const                         { return /*m_rgba.*/m_a; }

    operator unsigned long ()                           { return m_rgbaValue; }
    
    
    //Use This method with HEX values NOT long VALUES!!!!!!!!!
    const RGBAColor& operator = (unsigned long rgba)    { m_rgbaValue = rgba; return *this; }
};


#ifdef __cplusplus
}
#endif


// ---------------------------------------------------------------------
//  
// ---------------------------------------------------------------------

#endif // EV_PLUGIN_RGBACOLOR_H
