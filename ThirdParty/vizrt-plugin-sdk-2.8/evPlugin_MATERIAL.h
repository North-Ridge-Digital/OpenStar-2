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

#if ! defined( EV_PLUGIN_MATERIAL_H )
#define EV_PLUGIN_MATERIAL_H

#include "evPlugin_BASE.h"
#include "evPlugin_RGBAColor.h"


// ---------------------------------------------------------------------
// forward decls
// ---------------------------------------------------------------------
class CONTAINER;
class ANIMATION;


// ---------------------------------------------------------------------
//  
// ---------------------------------------------------------------------
//=========================================================================
// MATERIAL OBJECT
//=========================================================================
class MATERIAL : public BASE
{ 
public:

    void local();                               // get material of container, on which plugin is dragged on
    void operator=(char* container);            // material of container with containername
    void operator=(CONTAINER& container);       // material of CONTAINER
    void operator=(MATERIAL&);                  // copy material from another material

    int set_enlighted(int value);
    int get_enlighted(int *value);

    int set_color(RGBAColor value);             // set color
    int get_color(RGBAColor *value);            // get color

    int set_ambient(RGBAColor value);           // set ambient color
    int get_ambient(RGBAColor *value);          // get ambient color

    int set_diffuse(RGBAColor value);           // set diffuse color
    int get_diffuse(RGBAColor *value);          // get diffuse color

    int set_emission(RGBAColor value);          // set emission color
    int get_emission(RGBAColor *value);         // get emission color

    int set_specular(RGBAColor value);          // set specular color
    int get_specular(RGBAColor *value);         // get specular color

    int set_alpha(float value);                 // set alpha value
    int get_alpha(float *value);                // get alpha value

    int set_shininess(float value);             // set shininess value
    int get_shininess(float *value);            // get shininess value

    int get_animation(ANIMATION& animation);
    int create_animation();
    int delete_animation();
};

#endif // EV_PLUGIN_MATERIAL_H
