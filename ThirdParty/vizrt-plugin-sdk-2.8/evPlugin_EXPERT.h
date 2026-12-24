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

#if ! defined( EV_PLUGIN_EXPERT_H )
#define EV_PLUGIN_EXPERT_H

#include "evPlugin_BASE.h"


// ---------------------------------------------------------------------
// forward decls
// ---------------------------------------------------------------------
class CONTAINER;


// ---------------------------------------------------------------------
//  
// ---------------------------------------------------------------------
class EXPERT : public BASE
{
    public:
        void local();
        void operator=(CONTAINER&);
        void operator=(EXPERT&);

        int get_backside(bool *value);
        int set_backside(bool value);

        int get_wireframe(bool *value);
        int set_wireframe(bool value);

        int get_outline(bool *value);
        int set_outline(bool value);

        int get_twosided_lighting(bool *value);
        int set_twosided_lighting(bool value);

        int get_zbuffer_draw(bool *value);
        int set_zbuffer_draw(bool value);

        int get_line_antialiasing(bool *value);
        int set_line_antialiasing(bool value);

        int get_separate_specular(bool *value);
        int set_separate_specular(bool value);

        int get_wireframe_width(float *value);
        int set_wireframe_width(float value);

        int get_mirror(int *value);
        int set_mirror(int value);

        enum render_mode {ADD=0, BLEND, SUBTRACT, REV_SUBTRACT, MULTIPLY, REV_MULTIPLY };
        int get_render_mode(int *value);
        int set_render_mode(int value);

        enum transparency_mode {TR_BLEND=0, TR_MASK };
        int get_transparency_mode(int *value);
        int set_transparency_mode(int value);

        int get_shade_model(int *value);
        int set_shade_model(int value);

        int set_nof_render_loops(int iVal);
        int get_nof_render_loops(int *iVal);
};

#endif // EV_PLUGIN_EXPERT_H
