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

#if ! defined( EV_PLUGIN_CONTAINER_H )
#define EV_PLUGIN_CONTAINER_H


#include "evPlugin_BASE.h"


// ---------------------------------------------------------------------
// forward decls
// ---------------------------------------------------------------------
class VIZ_POSITION;
class ROTATION;
class SCALING;
class CENTER;
class ALPHA;
class KEY;
class MATERIAL;
class GEOMETRY;
class TEXTURE;
class PROJECTOR;
class PROJECTION_TARGET;
class EXPERT;
class MASK;
class MASK_TARGET;
class CLIPPER_TARGET;
class WINDOW_MASK;
class GEOREF;
class FUNCTION;
class evMatrix;
class DIRECTOR;
class ANIMATION;
class CONTAINER_FX;
class IMAGE;
class SHADER;

// ---------------------------------------------------------------------
//  
// ---------------------------------------------------------------------
//=========================================================================
// CONTAINER OBJECT
//=========================================================================
class CONTAINER : public BASE
{ 
public:

    void local();                   // with this function you get the container on which the plugin is 
    void operator=(char*);          // get container with name of container
#ifndef _LINUX
    void operator=(CONTAINER&);     // copy container from another
#endif
    void operator=(int);            

    int get_edited(bool *value);
    /*set this container as the edited container */
    int set_edited();

    // this method searches through the whole tree - the operator 'container = "$name"' searches
    // only underneeth the container/group, on which the plugin is dragged to!
    void global_search(char*);

    int get_id();                   // get object id

    int set_active(int value);      // set container visible (1) oder invisible (0)
    int get_active(int *value);     // is the container visible?
    
    int set_show(int value);        // should the container be rendered
    int get_show(int *value);
    
    // the container name
    int set_name(char* value);      // change the name of a container
    
    // returns a pointer to the name string in Viz
    // DO NOT MODIFY!!! use set_name() instead
    int get_name(char** value);
    
    
    int next();                     // get the next container in the tree
    int prev();                     // get the previous container in the tree
    int level_up  ();               // get the container one level up in tree
    int level_down();               // get the container one level down in tree

    // those two functions for traveling inside merged objects 
    int level_up_2  ();             // get the container one level up in tree
    int level_down_2();             // get the container one level down in tree

    // Add a container relative to this container. After add the container if the
    // newly created containers. (works like next(), prev()...)
    int add_prev();                 // add container previous to this one
    int add_next();                 // add container next to this one
    int add_level_down();           // add container one level down to this one

    int has_prev();                 // check if there are other containers previous/next/down to this container
    int has_next();
    int has_level_down();

    int delete_all();               // delete the container and all container under it
    int delete_under();             // delete only the containers under this container
    
    // move & copy
    enum where {NEXT=1, PREVIOUS=2, LEVEL_DOWN=3, LEVEL_UP=4}; 

    int move(CONTAINER& target, int where);     // move the container to target and where
    int copy(CONTAINER& target, int where);     // copy the container next, previous.... to target
    int copy(CONTAINER& target);                // copies the container to target container. warning: existing data will be overwritten!
     
    // set container properties
    int set_position(VIZ_POSITION&);            // set position of container with position object
    int set_rotation(ROTATION&);                // set rotation of container with rotation object
    int set_scaling(SCALING&);                  // set scaling of container with scaling object
    int set_center(CENTER&);                    // set center
    int set_alpha(ALPHA&);                      // set alpha of container
    int set_key(KEY&);                          // set key
    int set_material(MATERIAL&);                // set material of container
    int set_geometry(GEOMETRY&);                // give container a geometry
    int set_texture(TEXTURE&);                  // map on container a texture
    int set_multi_texture(int iId,TEXTURE&);    // map on container a multi texture
    int set_projector(PROJECTOR&);              // set projector object
    int set_projection_target(PROJECTION_TARGET&);    // set projection_target object

    int set_expert(EXPERT&);                    // set expert object

    int set_mask(MASK&);                        // set mask object
    int set_mask_target(MASK_TARGET&);          // set mask target object

    int set_clipper_target(CLIPPER_TARGET&);    // set clipper target object
    int set_window_mask(WINDOW_MASK&);          // set window_mask object
    int set_georef(GEOREF&);                    // set georef object
    int set_container_fx(CONTAINER_FX&);        // set container_fx object

    // set the active flags of container properties
    int set_alpha_active(int);                  // set active flag of alpha! 0 and 1
    int set_key_active(int);                    // set active flag of key
    int set_geometry_active(int);               // activate or inactivate geometry
    int set_expert_active(bool); 
    int set_mask_active(bool); 
    int set_mask_target_active(bool); 
    int set_clipper_target_active(bool); 
    int set_window_mask_active(bool); 
    int set_georef_active(bool);
    int set_container_fx_active(bool);

    // get container properties
    int get_position(VIZ_POSITION&);            // get the position of container
    int get_rotation(ROTATION&);                // get the rotation of container
    int get_scaling(SCALING&);                  // get scaling
    int get_center(CENTER&);                    // get center
    int get_alpha(ALPHA&);                      // get alpha object
    int get_key(KEY&);                          // get key
    int get_material(MATERIAL&);                // get material object
    int get_geometry(GEOMETRY&);                // get the geometry
    int get_texture(TEXTURE&);                  // get the texture
    int get_multi_texture(int iId,TEXTURE&);    // get the multi texture
    int get_projector(PROJECTOR&);              // get projector object
    int get_projection_target(PROJECTION_TARGET&);    // get projection_target object
    int get_expert(EXPERT&);                    // get expert object
    int get_expert_active(bool*);
    int get_mask(MASK&);                        // get mask object
    int get_mask_target(MASK_TARGET&);          // get mask target object
    int get_clipper_target(CLIPPER_TARGET&);    // get clipper target object
    int get_window_mask(WINDOW_MASK&);          // get window_mask object
    int get_georef(GEOREF&);                    // get georef object
    int get_container_fx(CONTAINER_FX&);        // get container_fx object
    int get_georefClosest(GEOREF&, bool searchTree);    // look for georef on the container and image
                                                        //  and up in the tree, until one is found

    // with get_function one can get hold of the plugin function, which is on the container 
    int get_function(FUNCTION& value, char*);
    // e.g. If you want to have a handle to a function plugin <Name> what is assigned to a container
    // use the following code
    // CONTAINER container.local();
    // FUNCTION function;
    // container.get_function(function, "MyFunction");
    // 
    // we have to use the get_function call with a function name, because it is possible to assign
    // more than one function to a container
   
    // get all function plugins of a container
    // create a local array of function objects and also pass the size of this array
    // the first unused function in this array will be "invalid": function_array[x].valid() == false
    // to mark the end of the array.
    int get_functions(FUNCTION function_array[], int size_array);

    
    // get the active flags of container properties
    int get_alpha_active(int*);                 // is alpha active
    int get_key_active(int*);                   // is key active
    int get_geometry_active(int*);              // is geometry active
    int get_mask_active(bool*); 
    int get_mask_target_active(bool*); 
    int get_clipper_target_active(bool*); 
    int get_window_mask_active(bool*); 
    int get_georef_active(bool*); 
    int get_container_fx_active(bool*); 

    
    // get the absolute position, rotation, scaling of container.
    // the the position of the object to the root coordinate system
    int get_absolute_position(float *x, float *y, float *z);
    int get_absolute_rotation(float *x, float *y, float *z);
    int get_absolute_scaling(float *x, float *y, float *z);
    
    // transformations of a container as matrix
    int get_transformation_matrix(evMatrix&);
    int set_transformation_matrix(evMatrix&);
    int get_inverse_matrix(evMatrix&);
    
    // open-status of tree under container (changes the display of the scenetree
    // in the GUI, does not influence rendering)
    int set_open(bool value);                   // open or close tree underneeth container
    int get_open(bool* value);                  // is tree open or close unterneeth
    
    // get the position of boundingbox of the container
    // lbb = left-bottom-back
    // rtf = right-top-front
    // this function is slow, so use this carefully!
    int get_bounding_box(float* lbb_x, float* lbb_y, float* lbb_z, float* rtf_x, float* rtf_y, float* rtf_z);
    int get_bounding_box_no_inactive_nodes(float* lbb_x, float* lbb_y, float* lbb_z, float* rtf_x, float* rtf_y, float* rtf_z);
    
    // this function can be used by opengl plugins to set a bounding box
    int set_bounding_box(float lbb_x, float lbb_y, float lbb_z, float rtf_x, float rtf_y, float rtf_z);
    
    // this function restores the bounding box parameters as they were before set_bound_box
    int reset_bounding_box();

    
    int create_material(char* value);           // create a material for the container. value is the 
                                                // name of the material in the database.If the material
                                                // is not found in the database, a default material is created
    int create_geometry(char* value);           // Create a geometry for the container.
                                                // value can be:
                                                // * BUILT_IN*GEOM*<GeomName> where GeomName is the Name of
                                                //   a geometry plugin.
                                                // * GEOM*ObjectName where ObjectName is the Name of an imported
                                                //   Geometry in the Viz Geometry Database
    int create_key();
    int create_alpha();
    int create_texture(char* value);            // Creates a texture for the material using an image defined by
    int create_multi_texture(int iId,char* value);          // Creates a texture for the material using an image defined by
                                                // value. e.g. IMAGE*ImageName
    int create_texture(IMAGE& image);           // Creates a texture for the material using an image id
    int create_multi_texture(int iId,IMAGE& image);         // Creates a texture for the material using an image id
    int create_function(char* value);           // Add a function plugin to a conatiner
                                                // A valid location would be BUILT_IN*FUNCTION*MyFunctionPlugin
    int create_projector();                     // creates a projector object
    int create_projection_target();             // creates a projection target object

    int create_expert();                        // creates an expert object
    int create_mask();                          // creates a mask object
    int create_mask_target();                   // creates a mask target object
    int create_clipper_target();                // creates a clipper target object
    int create_window_mask();                   // creates a window mask object
    int create_georef();                        // creates a georef object
    int create_container_fx();                  // creates a container_fx object

    int delete_material();                      // delete the material from container
    int delete_geometry();                      // delete the geometry from container
    int delete_key();                           // delete the key from this container
    int delete_alpha();                         // delete the alpha from this container
    int delete_texture();                       // delete the texture from this container
    int delete_multi_texture(int iId);                      // delete the texture from this container
    int delete_function(char* value);           // delete a function plugin from this container
                                                // do not call this function within the function plugin
                                                // that you want to remove!
    int delete_projector();                     // deletes the projetor object
    int delete_projection_target();             // deletes the projection target object

    int delete_expert();                        // deletes the expert object
    int delete_mask();                          // deletes the mask object
    int delete_mask_target();                   // deletes the mask target object
    int delete_clipper_target();                // deletes the clipper target object
    int delete_window_mask();                   // deletes the window_mask object
    int delete_georef();                        // deletes the georef object
    int delete_container_fx();                  // deletes the container_fx object

#ifdef _3DTF2
    enum quality    { QUAL_PIXEL=1, QUAL_LINEAR=2, QUAL_MIPMAP=3, QUAL_SHARPEN=4, QUAL_LINEAR_MIPMAP=5  };
    int attach_font_texture(FONT& font, int force_quality);
    int detach_font_texture(FONT& font);
#endif

    int get_director(DIRECTOR &director);       // get the director on the container
    int set_director(DIRECTOR& director);       // set the director for animations

    /*
        Geographical (longitude, latitude,z) to position (x,y) conversion

        The given container will be searched upwards until there is a container
         with an image with geographical data.
    */
    bool geo_llz2rs(double longitude, double latitude, double height ,float& x, float& y, float& z);
    bool geo_llz2rsLocal(double longitude, double latitude, double height ,float& x, float& y, float& z);
    bool geo_rs2llz(float x, float y, float z, double& longitude, double& latitude, double& height);
    bool geo_rs2llzLocal(float x, float y, float z, double& longitude, double& latitude, double& height);

    // Normalized means that x,y are between [0,1] (i.e. for texture coordinates where image size is not important)
    bool geo_llz2rsNormalized(double longitude, double latitude, double height ,float& x, float& y, float& z);
    bool geo_rs2llzNormalized(float x, float y, float z, double& longitude, double& latitude, double& height);

    // Model means "natural" values of the projection (i.e. without translating to raster=image space.. we might have no image at all)
    bool geo_llz2rsModel(double longitude, double latitude, double height ,float& x, float& y, float& z);
    bool geo_rs2llzModel(float x, float y, float z, double& longitude, double& latitude, double& height);

    bool is_geo_image(void);
    bool geo_get_bbox(float& minx, float& maxx, float& miny, float& maxy);
    int  set_force_transparency(int force);
    int  get_force_transparency(int *force);

    int set_force_calculate_matrix();


    int set_viewport_mask(int pos, bool val);
    int reset_viewport_mask(bool val);

    enum rot_order {ROT_ORDER_XYZ = 0, ROT_ORDER_ZYX = 1 };
    int get_rotations_order(void);              // Returns enum rot_order above
    void set_rotations_order(int rotOrder);     // Set enum rot_order above
    int set_draw_geometry_active(int value);        // set container to draw the geometry 
    int get_draw_geometry_active(int *value);       // is the container drawing the geometry?

    int set_pickable(int value);        // Set container "pickability" when we do DROP_PICKABLE command
    int get_pickable(int *value);       // Is the container pickable/selectable when we do DROP_PICKABLE command


    // position and scale the container on a pixel basis
    int face_camera(void);                                  // this will set the rotation to make the container face the current camera

    // you have to check the return values of these functions.
    // If the object does not face the camera exactly (use the 
    // face_camera function above) the per pixel access of a container
    // will not work. In this case the return value will be 0.
    int set_screen_position(float pos_x, float pos_y);      // set the screen position per pixel
    int get_screen_position(float* pos_x, float* pos_y, float* pos_z); 

    int set_screen_size(float size_x, float size_y);    // set the size of the container on screen per pixel
    int get_screen_size(float* size_x, float* size_y);      // get the size of the container on screen per pixel
    
    // This will return true even if object is not facing camera.
    // object position will be the center of the max bounding box
    // object size will be max bounding box 
    // if normalized is on ( default ) the size and position will be normalized to editor size 

    int get_2d_screen_data(float* pos_x, float* pos_y, float* pos_z,float* size_x, float* size_y , bool bNormalized = true);


    // animation api
    int get_animation(ANIMATION& animation);
    int create_animation();
    int delete_animation();
    int get_render_loop_index(int *iVal);

    // These functions can only be called from the RENDER_CONTAINER function.
    int render(bool render_transformation);             // render the container with texture, material ...
    int render_geometry(bool render_transformation);    // render the geometry only
    enum dropType
    {
        eDrop,
        eDropIn,
        eDropZ,
        eDropInZ,
        eDropPickable
    };
    /*
        use this to send mouse position to the renderer and to perform a pick 
        it will work only with editor type renderer
        on success the container will come the selected container 
        Distance will be the gl distance of the selected object 
    */
    int get_drop(dropType eDrop, int x, int y ,float *fDistance);

    int set_sort_order(int order);
    int get_sort_order(int *order);

    

    enum  
    {
        e_pickRegular ,
        e_dontPickMe ,
        e_dontPickMyKids
    };
    int  set_pickable_options(int iPickOptions);
    int  get_pickable_options(int *iPickOptions);
    int  get_cursor_pos(int *iVal);
    int  set_cursor_pos(int iVal);

    int  set_have_sub_select_childs(bool bVal);
    int  get_have_sub_select_childs(bool *bVal);
    int  set_sub_select_childs_range(int iS ,int iE);
    int  get_sub_select_childs_range(int *iS ,int *iE);
    int  get_bounding_box_selection_scale(float *X, float *fY);
    int  set_bounding_box_selection_scale(float fX, float fY);
    int  set_columnar(bool bVal);
    int  get_columnar(bool *bVal);
    int  set_RTL_write(bool bVal);
    int  get_RTL_write(bool *bVal);
    int  set_have_multi_selection(bool bVal);
    int  get_have_multi_selection(bool *bVal);

    
    int get_shader(SHADER& value, const char* name = 0);
    int create_shader(char* sShader);

};

#endif // EV_PLUGIN_CONTAINER_H
