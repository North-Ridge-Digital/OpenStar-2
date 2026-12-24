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

#if ! defined( EV_PLUGIN_TEXTURE_H )
#define EV_PLUGIN_TEXTURE_H

#include "evPlugin_BASE.h"


// ---------------------------------------------------------------------
// forward decls
// ---------------------------------------------------------------------
class CONTAINER;
class IMAGE;
class ANIMATION;
class evMatrix;

// ---------------------------------------------------------------------
//  
// ---------------------------------------------------------------------
//=========================================================================
// TEXTURE OBJECT
//=========================================================================
class TEXTURE : public BASE
{
public:
    void local();                               // get texture of container, on which plugin is dragged on
    void operator=(char* container);            // texture of container with containername
    void operator=(CONTAINER& container);       // texture of CONTAINER
#ifndef _LINUX    
    void operator=(TEXTURE&);                   // copy texture from another texture
#endif  
    
    enum optimize {TEXTURE_OPTIMIZE_QUALITY =1 ,TEXTURE_OPTIMIZE_MEMORY = 0 };
    enum compression 
    {
        TEXTURE_COMPRESSION_NONE,
        TEXTURE_COMPRESSION_DXT1,
        TEXTURE_COMPRESSION_DXT3,
        TEXTURE_COMPRESSION_DXT5
    };

    
    enum mapping    { MAP_VERTEX=2, MAP_LINEAR=1, MAP_REFLECT=3 };
    int get_map_type(int *value);               // get the type of mapping -> enum mapping values
    int set_map_type(int value);                // set the type of mapping with the mapping enum values
    
    enum environment    { ENV_BLEND=0x0BE2, ENV_DECAL=0x2101, ENV_MODULATE=0x2100 };
    int get_env_type(int *value);               // get the environment type -> enum environment values
    int set_env_type(int value);                // set the type of environment with the environment enum values
    
    enum quality    { QUAL_PIXEL=1, QUAL_LINEAR=2, QUAL_MIPMAP=3, QUAL_SHARPEN=4 };
    int get_qual_type(int *value);              // get the type of quality -> enum quality values
    int set_qual_type(int value);               // set the type of quality with the quality enum values
    
    enum color_quality  { QUAL_32BIT=1, QUAL_16BIT=2 };
    int get_color_qual_type(int *value);        // get the type of color_quality -> enum color_quality values
    int set_color_qual_type(int value);         // set the type of color_quality with the color_quality enum values
    
    enum effect     { EFFECT_BLUR=0, EFFECT_MOSAIC=1};
    int get_effect_type(int *value);            // get the type of effect -> effect enum values
    int set_effect_type(int value);             // set the type of effect with the effect enum values

    enum wrap       { WRAP_REPEAT=0x2901, WRAP_CLAMP=0x2900 };
    int get_wrap_type(int *value);              // get the type of wrap -> wrap enum values
    int set_wrap_type(int value);               // set the type of wrap with the wrap enum values

    enum blend      { BLEND_ALPHA=0, BLEND_BLEND=1 };
    int get_blend_type(int *value);             // get the type of blend -> blend enum values
    int set_blend_type(int value);              // set the type of blend with the blend enum values


    int get_map_pos_x(float *value);            // get the mapping x position
    int set_map_pos_x(float value);             // set the mapping x position

    int get_map_pos_y(float *value);            // get the mapping y position
    int set_map_pos_y(float value);             // set the mapping y position

    int get_map_rot_x(float *value);            // get the mapping x rotation
    int set_map_rot_x(float value);             // set the mapping x rotation

    int get_map_rot_y(float *value);            // get the mapping y rotation
    int set_map_rot_y(float value);             // set the mapping y rotation

    int get_map_rot_z(float *value);            // get the mapping z rotation
    int set_map_rot_z(float value);             // set the mapping z rotation

    int get_map_scale_x(float *value);          // get the mapping x scaling
    int set_map_scale_x(float value);           // set the mapping x scaling

    int get_map_scale_y(float *value);          // get the mapping y scaling
    int set_map_scale_y(float value);           // set the mapping y scaling

    int get_blend_value(float *value);          // get the value of blending
    int set_blend_value(float value);           // set blending value
    
    int get_effect_value(float *value);         // get the value of effect
    int set_effect_value(float value);          // set effect value
    
    int get_image_width(int *value);            // get the width of the image
    
    int get_image_height(int *value);           // set the width of the image

    int set_image_size(int width, int height);  // set the size of image
    
    int set_image(char* location);              // set the image with location
    int set_image(IMAGE& image);                // set the image with image
    
    int get_image(IMAGE& value);

    int set_image2(IMAGE& image);               // set the image with image
    int reset_image2();
    
    int get_image2(IMAGE& value);

    int draw_texture(float cur_texcoord_scale, float load_bias_s, float load_bias_t);
    int set_optimize(optimize val);

    int get_texture_matrix(evMatrix&); 


    int subtexload3D(int which, int level, int xoffset, int yoffset, int width, int height,void *pixels);
                                            
    /* DO NOT USE THIS IF YOU DON'T KNOW WHAT YOU ARE DOING */
    int create_texture(IMAGE& image);
    int delete_texture();
    
    int get_animation(ANIMATION& animation);
    int create_animation();
    int delete_animation();

    int set_compression(compression val);
    int get_compression(compression *val);
};

#endif // EV_PLUGIN_TEXTURE_H
