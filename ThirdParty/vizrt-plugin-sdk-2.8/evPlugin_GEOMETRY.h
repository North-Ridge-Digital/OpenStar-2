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

#if ! defined( EV_PLUGIN_GEOMETRY_H )
#define EV_PLUGIN_GEOMETRY_H

#include "evPlugin_BASE.h"


// ---------------------------------------------------------------------
// forward decls
// ---------------------------------------------------------------------
class CONTAINER;
class PLUGIN_PARAMETER;
class GEOMETRY_MODIFIER;
class ANIMATION;


// ---------------------------------------------------------------------
// GEOMETRY OBJECT
// ---------------------------------------------------------------------
class GEOMETRY : public BASE
{ 
public:

    void local();                               // get gemoetry of container, on which plugin is dragged on
    void operator=(char* container);            // gemoetry of container with containername
    void operator=(CONTAINER& container);       // gemoetry of CONTAINER
    void operator=(GEOMETRY&);                  // copy gemoetry from another gemoetry
    
    int set(PLUGIN_PARAMETER&);                 // with class PLUGIN_PARAMETER you can manipulate all values of geometry
    int get(PLUGIN_PARAMETER&);                 // with class PLUGIN_PARAMETER get all values of geometry
    
    int set_texcoord_scale(float);              // Modifies scaling of texture vertices. Texture vertices are scaled
    int get_texcoord_scale(float*);             // between 0.0 and 1.0. If you need a different range, send you texture
                                                // vertices between 0.0 and 1.0 but use a different scale factor
    
    
    // returns a pointer to the name string in Viz. Do NOT modify!!!
    int get_type(char** value);
    
    // if the geometry is a plugin, it will mark the geometry for a rebuild
    int rebuild(void);
    
    // do not mark the geometry, rebuild it right now!!!
    int rebuild_now(void);
    
    int build_new_geom();       // builds a new geometry
    int geom_done();            // ends geometry building
    int geom_save(char *name);  // save the geometry to the database; set name to NULL to save to current db location
    
    // use the DETAIL_XY and STYLE_XY defines together with this function.
    int set_detail_setting(int value);

    int get_detail(int *value); // get the currently used level of detail of the GEOMETRY object

    int dispatcher(unsigned long msg, unsigned long param, unsigned long& ret);
    int get_geom_modifier(int geom_type, int lod, GEOMETRY_MODIFIER& geom_modifier);

    int get_bounding_box(float* lbb_x, float* lbb_y, float* lbb_z, float* rtf_x, float* rtf_y, float* rtf_z);

    int get_animation(ANIMATION& animation);
    int create_animation();
    int delete_animation();

    int get_build_count(int* build_count);
};

#endif // EV_PLUGIN_GEOMETRY_H
