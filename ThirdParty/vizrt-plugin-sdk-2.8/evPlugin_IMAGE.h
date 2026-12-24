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

#if ! defined( EV_PLUGIN_IMAGE_H )
#define EV_PLUGIN_IMAGE_H

#include "evPlugin_BASE.h"
#include "evPlugin_SCENE.h" // due to set_subScene_scene


// ---------------------------------------------------------------------
// forward decls
// ---------------------------------------------------------------------
class GEOREF;


//=========================================================================
// IMAGE OBJECT
//=========================================================================
class IMAGE : public BASE
{ 
public:

    
    void operator=(char*);                      // get image with location
    void operator=(IMAGE&);                     // image from image
    int get_id();                               // get the object_id from image
   
    int reload();                               // reload the image, if the file on disk has changed.
                                                // the image is loaded automatically if it is accessed
    int close();                                // close the image
            
    int get_name(char** value);
    int get_location(char** value);

    int get_size(int *x, int *y);               // get the size of the image
    
    int get_data(unsigned char **data);         // get the pointer to image-data
    
    int set_pixel(int x, int y, unsigned long color);   // set pixel
    int get_pixel(int x, int y, unsigned long *color);  // get pixel
    
    int get_format(int *format);                // get format (GLenum -> e.g. GL_RGBA, GL_RGB, GL_ALPHA)
    
    int scale(int x, int y);                    // scale the image
    int crop(int left, int right, int up, int down);    // crop the image - left -> cut off int pixel from left side 
                                                        //                  right -> cut off int pixel from right side
                                                        //                  up -> cut off int pixel from the top
                                                        //                  down -> cut off int pixel from the bottom
    int flip(char how);                         // flip the image -> how = 'x' or 'y'
    int blur(float value);                      // blur the image
    

    int rebuild_texture();                      // rebuild the texture
                                                // A texture will be generated out if the image (resize of the image,
                                                // if neccessary and load it into texture memory
                                                // call this function if the image content has changed
    
    void copy(IMAGE&);                          // copy - so original won't be changed 

    int subtexload(int level, int xoffset, int yoffset, int width, int height, int format, int type, void *pixels);
                                                // level -> specifies the level of detail number
                                                // xoffset -> texel offset in the x direction
                                                // yoffset -> texel offset in the y direction
                                                // format -> format of the pixel data
                                                // type -> data type of pixel data
        

    int get_chromakey(bool *value);             // get the internal_chromakey status
    int set_chromakey(bool value);              // set the internal_chromakey status
    int get_chromakey_params(float *params);    // get the internal_chromakey params
    int set_chromakey_params(float *params);    // set the internal_chromakey params

    int get_load_scale(float scale[4]);
    int set_load_scale(float scale[4]);
    
    int get_load_bias(float bias[4]);
    int set_load_bias(float bias[4]);
    int setSubtexload(int xoffset, int yoffset, int width, int height);
    int createImage(int width , int height,int format);
    int createImage(const char* file_name);
    int createImage(const void* buffer, unsigned long size); // create tiff/geotiff from memory
    int setImageFormat(int  format);
    int setImageSize(int width , int height);
    int saveImage(const char* location);        // save an image to the database
    int saveImage();                            // save the image under its current name

    bool geo_llz2rs(double longitude, double latitude, double height ,float& x, float& y, float& z);
    bool geo_rs2llz(float x, float y, float z, double& longitude, double& latitude, double& height);
    bool is_geo_image(void);
    bool geo_get_bbox(float& minx, float& maxx, float& miny, float& maxy);

    // Normalized means that x,y are between [0,1] (i.e. for texture coordinates where image size is not important)
    bool geo_llz2rsNormalized(double longitude, double latitude, double height ,float& x, float& y, float& z);
    bool geo_rs2llzNormalized(float x, float y, float z, double& longitude, double& latitude, double& height);

    // Model means "natural" values of the projection (i.e. without translating to raster=image space.. we might have no image at all)
    bool geo_llz2rsModel(double longitude, double latitude, double height ,float& x, float& y, float& z);
    bool geo_rs2llzModel(float x, float y, float z, double& longitude, double& latitude, double& height);

    // For custom viz geo reference plugins
    bool geo_get_viz_custom_cmd(long cmd, int index, double& x, double& y, double& lon, double& lat, long& status);
    int set_must_update_external(bool val );
    int delete_image();

    int get_georef(GEOREF&);                    // get georef object
    int set_georef(GEOREF&);                    // set georef object
    int create_georef(void);                    // creates a georef object
    int delete_georef(void);                    // deletes the georef object

	//free the image data as soon as you define it ( even not in on air mode ) 
	int get_force_free_image_data_after_define(bool *bVal ) ;
    int set_force_free_image_data_after_define(bool bVal);

	int SetCompressionLevel(int iVal) ;
	int GetCompressionLevel(int *iVal) ;
    


};

#endif // EV_PLUGIN_IMAGE_H
