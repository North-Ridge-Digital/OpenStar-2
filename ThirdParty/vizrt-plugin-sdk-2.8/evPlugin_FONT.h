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

#if ! defined( EV_PLUGIN_FONT_H )
#define EV_PLUGIN_FONT_H

#include "evPlugin_BASE.h"


// ---------------------------------------------------------------------
// forward decls
// ---------------------------------------------------------------------
class GEOMETRY_MODIFIER;


// ---------------------------------------------------------------------
// 
// ---------------------------------------------------------------------
//=========================================================================
// FONT OBJECT
//=========================================================================
class FONT : public BASE
{ 
public:

    void operator=(char*);
    void operator=(FONT&);
    int get_id();
   
    int reload();                               // reload the font, if closed ! -> font is already loaded, with = operator !
    int close();                                // close the font
    
    int get_char_name(int character, const char** name);// get the name
    int get_char_used(int character, bool* value);      // is char used in this font
    int get_char_advance(int character, float* value);  // char advance
    int get_char_width(int character, float* value);    // char width
    int get_char_height(int character, float* value);   // char height

    int get_char_kerning(int character1, int character2, float* value); // get the kerning between two characters
    int set_char_kerning(int character1, int character2, float value);  // set the kerining between two characters
    int get_bounding_box(float *llx,float *lly,float *urx,float *ury);
    int get_geom_modifier(int geom_type, int lod, int character, GEOMETRY_MODIFIER& geom_modifier);  
    int get_char_index(int character, int *index);// get the name
};


#endif // EV_PLUGIN_FONT_H
