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


#ifndef __API_FUNCTIONS_H__
#define __API_FUNCTIONS_H__

class OBJECTBASE;
class CONTAINER;
class SCENE;
class GEOMETRY;
class SensorBufferData;
class RENDERER_BASE;

#ifndef _EVEREST
#include <vizOpenGL.h>
#endif
#include <vizOGLContext.h>

#ifdef __cplusplus
    #define EXTERN_C    extern "C"
#else
    #define EXTERN_C
#endif

#ifdef _WINNT
    #if defined(_WINDLL) || defined(_USRDLL)
    #define PLUGINFUNC      EXTERN_C __declspec(dllexport)
    #define PLUGIN_EXTERN   EXTERN_C __declspec(dllimport)
#else
        #define PLUGINFUNC      EXTERN_C __declspec(dllexport)
        #define PLUGIN_EXTERN   EXTERN_C __declspec(dllexport)
    #endif
#else
    #define PLUGINFUNC
    #define PLUGIN_EXTERN   extern
#endif

#ifdef __cplusplus
extern "C" {
#endif

PLUGIN_EXTERN void _api__push_object(OBJECTBASE *object);
PLUGIN_EXTERN void _api__pop_object(void);

PLUGIN_EXTERN OBJECTBASE * _api__get_object(void);

PLUGIN_EXTERN void _api__push_scene(SCENE*);
PLUGIN_EXTERN void _api__pop_scene(void);

PLUGIN_EXTERN SCENE * _api__get_scene(void);
RENDERER_BASE *_api_utility_get_current_editor();



PLUGIN_EXTERN int _api__get_objectid(char* container, char* object, int type);
PLUGIN_EXTERN int _api__get_objectid_local(char* object, int type);
PLUGIN_EXTERN int _api__get_objectid_from_id(int object_id, char* object, int type);
PLUGIN_EXTERN int _api__get_objectid_from_objectid(int id);
PLUGIN_EXTERN int _api__get_objectid_global(char* container, char* object,int type);
PLUGIN_EXTERN int _api__object_valid(int object_id);
PLUGIN_EXTERN int _api__set_changed(int object_id);
PLUGIN_EXTERN int _api__get_location(int object_id,const char **chLocation);
PLUGIN_EXTERN int _api__load_from_location(int *object_id,const char *chLocation);



PLUGIN_EXTERN int _api__get_cameraid(int camera_number, char* object, int type);
PLUGIN_EXTERN int _api__get_cameraid_local(char* object, int type);

PLUGIN_EXTERN int _api__get_lightid(int light_number, char* object, int type);
PLUGIN_EXTERN int _api__get_lightid_local(char* object, int type);

PLUGIN_EXTERN int _api__get_sceneid_local(char* object, int type);


// CONTAINER
PLUGIN_EXTERN int _api__container_get_edited(int object_id, bool *value);
PLUGIN_EXTERN int _api__container_set_edited(int object_id);
PLUGIN_EXTERN int _api__container_set_active(int object_id, int value);
PLUGIN_EXTERN int _api__container_get_active(int object_id, int *value);
PLUGIN_EXTERN int _api__container_set_show(int object_id, int value);
PLUGIN_EXTERN int _api__container_get_show(int object_id, int *value);
PLUGIN_EXTERN int _api__container_get_pickable(int object_id, int *value);
PLUGIN_EXTERN int _api__container_set_pickable(int object_id, int value);
PLUGIN_EXTERN int _api__container_set_name(int object_id, char *value);
PLUGIN_EXTERN int _api__container_get_name(int object_id, char **value);
PLUGIN_EXTERN int _api__container_next(int* object_id);
PLUGIN_EXTERN int _api__container_prev(int* object_id);
PLUGIN_EXTERN int _api__container_level_up(int* object_id);
PLUGIN_EXTERN int _api__container_level_down(int* object_id);

// those two functions for traveling inside merged objects 
PLUGIN_EXTERN int _api__container_level_up_2(int* object_id);
PLUGIN_EXTERN int _api__container_level_down_2(int* object_id);

PLUGIN_EXTERN int _api__container_add(int* object_id, int where);
PLUGIN_EXTERN int _api__container_delete(int object_id);
PLUGIN_EXTERN int _api__container_delete_under(int object_id);
PLUGIN_EXTERN int _api__container_move(int object_id, int target_id, int where);
PLUGIN_EXTERN int _api__container_copy(int object_id, int target_id, int where);
PLUGIN_EXTERN int _api__container_copy_props(int object_id, int target_id);
PLUGIN_EXTERN int _api__container_has_neighbour(int object_id, int where);

PLUGIN_EXTERN int _api__container_set_position(int object_id, int value);
PLUGIN_EXTERN int _api__container_set_rotation(int object_id, int value);
PLUGIN_EXTERN int _api__container_set_scaling(int object_id, int value);
PLUGIN_EXTERN int _api__container_set_center(int object_id, int value);
PLUGIN_EXTERN int _api__container_set_alpha(int object_id, int value);
PLUGIN_EXTERN int _api__container_set_key(int object_id, int value);
PLUGIN_EXTERN int _api__container_set_material(int object_id, int value);
PLUGIN_EXTERN int _api__container_set_geometry(int object_id, int value);
PLUGIN_EXTERN int _api__container_set_texture(int object_id, int value);
PLUGIN_EXTERN int _api__container_set_multi_texture(int object_id, int iId,int value);

PLUGIN_EXTERN int _api__container_set_alpha_active(int object_id, int value);
PLUGIN_EXTERN int _api__container_set_key_active(int object_id, int value);
PLUGIN_EXTERN int _api__container_set_geometry_active(int object_id, int value);

PLUGIN_EXTERN int _api__container_set_open(int object_id, bool value);

PLUGIN_EXTERN int _api__container_set_expert(int object_id, int value);
PLUGIN_EXTERN int _api__container_set_expert_active(int object_id, bool value);

PLUGIN_EXTERN int _api__container_set_mask(int object_id, int value);
PLUGIN_EXTERN int _api__container_set_mask_active(int object_id, bool value);
PLUGIN_EXTERN int _api__container_set_mask_target(int object_id, int value);
PLUGIN_EXTERN int _api__container_set_mask_target_active(int object_id, bool value);

PLUGIN_EXTERN int _api__container_set_clipper_target(int object_id, int value);
PLUGIN_EXTERN int _api__container_set_clipper_target_active(int object_id, bool value);

PLUGIN_EXTERN int _api__container_set_window_mask(int object_id, int value);
PLUGIN_EXTERN int _api__container_set_window_mask_active(int object_id, bool value);

PLUGIN_EXTERN int _api__container_set_georef(int object_id, int value);
PLUGIN_EXTERN int _api__container_set_georef_active(int object_id, bool value);

PLUGIN_EXTERN int _api__container_set_container_fx(int object_id, int value);
PLUGIN_EXTERN int _api__container_set_container_fx_active(int object_id, bool value);

PLUGIN_EXTERN int _api__container_get_position(int object_id, int* value);
PLUGIN_EXTERN int _api__container_get_rotation(int object_id, int* value);
PLUGIN_EXTERN int _api__container_get_scaling(int object_id, int* value);
PLUGIN_EXTERN int _api__container_get_center(int object_id, int* value);
PLUGIN_EXTERN int _api__container_get_alpha(int object_id, int* value);
PLUGIN_EXTERN int _api__container_get_key(int object_id, int* value);
PLUGIN_EXTERN int _api__container_get_material(int object_id, int* value);
PLUGIN_EXTERN int _api__container_get_geometry(int object_id, int* value);
PLUGIN_EXTERN int _api__container_get_texture(int object_id, int* value);
PLUGIN_EXTERN int _api__container_get_multi_texture(int object_id,int iId, int* value);

PLUGIN_EXTERN int _api__container_get_alpha_active(int object_id, int* value);
PLUGIN_EXTERN int _api__container_get_key_active(int object_id, int* value);
PLUGIN_EXTERN int _api__container_get_geometry_active(int object_id, int* value);

PLUGIN_EXTERN int _api__container_get_absolute_position(int object_id, float *x, float *y, float *z);
PLUGIN_EXTERN int _api__container_get_absolute_rotation(int object_id, float *x, float *y, float *z);
PLUGIN_EXTERN int _api__container_get_absolute_scaling(int object_id, float *x, float *y, float *z);

PLUGIN_EXTERN int _api__container_get_open(int object_id, bool* value);

PLUGIN_EXTERN int _api__container_get_expert(int object_id, int *value);
PLUGIN_EXTERN int _api__container_get_expert_active(int object_id, bool *value);

PLUGIN_EXTERN int _api__container_get_mask(int object_id, int *value);
PLUGIN_EXTERN int _api__container_get_mask_active(int object_id, bool *value);
PLUGIN_EXTERN int _api__container_get_mask_target(int object_id, int *value);
PLUGIN_EXTERN int _api__container_get_mask_target_active(int object_id, bool *value);

PLUGIN_EXTERN int _api__container_get_clipper_target(int object_id, int *value);
PLUGIN_EXTERN int _api__container_get_clipper_target_active(int object_id, bool *value);

PLUGIN_EXTERN int _api__container_get_window_mask(int object_id, int *value);
PLUGIN_EXTERN int _api__container_get_window_mask_active(int object_id, bool *value);

PLUGIN_EXTERN int _api__container_get_georef(int object_id, int *value);
PLUGIN_EXTERN int _api__container_get_georefClosest(int object_id, int *value, bool searchTree);
PLUGIN_EXTERN int _api__container_get_georef_active(int object_id, bool *value);

PLUGIN_EXTERN int _api__container_get_container_fx(int object_id, int *value);
PLUGIN_EXTERN int _api__container_get_container_fx_active(int object_id, bool *value);

PLUGIN_EXTERN int _api__container_get_bounding_box(int object_id, float* lbb_x, float* lbb_y, float* lbb_z, float* rtf_x, float* rtf_y, float* rtf_z);
PLUGIN_EXTERN int _api__container_get_bounding_box_no_inactive_nodes(int object_id, float* lbb_x, float* lbb_y, float* lbb_z, float* rtf_x, float* rtf_y, float* rtf_z);
PLUGIN_EXTERN int _api__container_set_bounding_box(int object_id, float lbb_x, float lbb_y, float lbb_z, float rtf_x, float rtf_y, float rtf_z);
PLUGIN_EXTERN int _api__container_reset_bounding_box(int object_id);

PLUGIN_EXTERN int _api__container_create_material(int object_id, char* value);
PLUGIN_EXTERN int _api__container_create_geometry(int object_id, char* value);
PLUGIN_EXTERN int _api__container_create_key(int object_id);
PLUGIN_EXTERN int _api__container_create_alpha(int object_id);
PLUGIN_EXTERN int _api__container_create_texture(int object_id, char* value);
PLUGIN_EXTERN int _api__container_create_multi_texture(int object_id,int iId , char* value);



PLUGIN_EXTERN int _api__container_create_texture_from_image_id(int iObjectID, int iImageID);
PLUGIN_EXTERN int _api__container_create_multi_texture_from_image_id(int iObjectID, int iId,int iImageID);

PLUGIN_EXTERN int _api__container_create_function(int object_id, char* value);

PLUGIN_EXTERN int _api__container_delete_material(int object_id);
PLUGIN_EXTERN int _api__container_delete_geometry(int object_id);
PLUGIN_EXTERN int _api__container_delete_key(int object_id);
PLUGIN_EXTERN int _api__container_delete_alpha(int object_id);
PLUGIN_EXTERN int _api__container_delete_texture(int object_id);
PLUGIN_EXTERN int _api__container_delete_multi_texture(int object_id, int Iid);



PLUGIN_EXTERN int _api__container_delete_function(int object_id, char* name);
PLUGIN_EXTERN int _api__container_get_function(int object_id, int* value, char* function_name);
PLUGIN_EXTERN int _api__container_get_function_plugins(int object_id, int function_id_array[], int array_size);
PLUGIN_EXTERN int _api__container_get_transformation_matrix(int object_id, float* value);
PLUGIN_EXTERN int _api__container_set_transformation_matrix(int object_id, float* value);
PLUGIN_EXTERN int _api__container_get_inverse_matrix(int object_id, float* value);

PLUGIN_EXTERN int _api__container_get_projector_mask(int object_id, int* value);
PLUGIN_EXTERN int _api__container_set_projector_mask(int object_id, int value);
PLUGIN_EXTERN int _api__container_get_projector_fovy(int object_id, float* value);
PLUGIN_EXTERN int _api__container_set_projector_fovy(int object_id, float value);
PLUGIN_EXTERN int _api__container_get_projector_tex_scale(int object_id, float *scale);
PLUGIN_EXTERN int _api__container_set_projector_tex_scale(int object_id, float *scale);
PLUGIN_EXTERN int _api__container_get_projector_tex_bias(int object_id, float *bias);
PLUGIN_EXTERN int _api__container_set_projector_tex_bias(int object_id, float *bias);

PLUGIN_EXTERN int _api__container_get_projection_target_mask(int object_id, int* value);
PLUGIN_EXTERN int _api__container_set_projection_target_mask(int object_id, int value);

PLUGIN_EXTERN int _api__container_has_projector(int object_id);
PLUGIN_EXTERN int _api__container_has_projection_target(int object_id);

PLUGIN_EXTERN int _api__container_create_projector(int object_id);
PLUGIN_EXTERN int _api__container_create_projection_target(int object_id);
PLUGIN_EXTERN int _api__container_create_expert(int object_id);
PLUGIN_EXTERN int _api__container_create_mask(int object_id);
PLUGIN_EXTERN int _api__container_create_mask_target(int object_id);
PLUGIN_EXTERN int _api__container_create_clipper_target(int object_id);
PLUGIN_EXTERN int _api__container_create_window_mask(int object_id);
PLUGIN_EXTERN int _api__container_create_georef(int object_id);
PLUGIN_EXTERN int _api__container_create_container_fx(int object_id);

PLUGIN_EXTERN int _api__container_delete_projector(int object_id);
PLUGIN_EXTERN int _api__container_delete_projection_target(int object_id);
PLUGIN_EXTERN int _api__container_delete_expert(int object_id);
PLUGIN_EXTERN int _api__container_delete_mask(int object_id);
PLUGIN_EXTERN int _api__container_delete_mask_target(int object_id);
PLUGIN_EXTERN int _api__container_delete_clipper_target(int object_id);
PLUGIN_EXTERN int _api__container_delete_window_mask(int object_id);
PLUGIN_EXTERN int _api__container_delete_georef(int object_id);
PLUGIN_EXTERN int _api__container_delete_container_fx(int object_id);
#ifdef _3DTF2
  PLUGIN_EXTERN int _api__container_attach_font_texture(int object_id, int font_id, int force_quality);
  PLUGIN_EXTERN int _api__container_detach_font_texture(int object_id, int font_id);
#endif
PLUGIN_EXTERN int _api__container_get_director(int object_id, int *director);
PLUGIN_EXTERN int _api__container_set_director(int object_id, int director);
PLUGIN_EXTERN bool _api__container_geo_llz2rs(int object_id, 
                        double latitude, double longitude, double height, float& x, float& y, float& z);
PLUGIN_EXTERN bool _api__container_geo_llz2rsLocal(int object_id, 
                        double latitude, double longitude, double height, float& x, float& y, float& z);
PLUGIN_EXTERN bool _api__container_geo_rs2llz(int object_id, 
                        float x, float y, float z, double& longitude, double& latitude, double& height);
PLUGIN_EXTERN bool _api__container_geo_rs2llzLocal(int object_id, 
                        float x, float y, float z, double& longitude, double& latitude, double& height);
PLUGIN_EXTERN bool _api__container_geo_llz2rsNormalized(int object_id, 
                        double latitude, double longitude, double height, float& x, float& y, float& z);
PLUGIN_EXTERN bool _api__container_geo_rs2llzNormalized(int object_id, 
                        float x, float y, float z, double& longitude, double& latitude, double& height);
PLUGIN_EXTERN bool _api__container_geo_llz2rsModel(int object_id, 
                        double latitude, double longitude, double height, float& x, float& y, float& z);
PLUGIN_EXTERN bool _api__container_geo_rs2llzModel(int object_id, 
                        float x, float y, float z, double& longitude, double& latitude, double& height);
PLUGIN_EXTERN bool _api__container_is_geo_image(int object_id);
PLUGIN_EXTERN bool _api__container_geo_get_bbox(int object_id,
                        float& minx, float& maxx, float& miny, float& maxy);
PLUGIN_EXTERN int _api__container_set_force_transparency(int object_id, int force);
PLUGIN_EXTERN int _api__container_get_force_transparency(int object_id, int *force);
PLUGIN_EXTERN int _api__container_set_viewport_mask(int object_id, int pos, bool val);
PLUGIN_EXTERN int _api__container_reset_viewport_mask(int object_id, bool val);
PLUGIN_EXTERN int _api__container_get_rotations_order(int object_id);
PLUGIN_EXTERN void _api__container_set_rotations_order(int object_id, int rotOrder);
PLUGIN_EXTERN int _api__container_set_draw_geometry_active(int object_id, int v);
PLUGIN_EXTERN int _api__container_get_draw_geometry_active(int object_id, int *v);
PLUGIN_EXTERN int _api__container_get_animation(int object_id, int* anim);
PLUGIN_EXTERN int _api__container_create_animation(int object_id);
PLUGIN_EXTERN int _api__container_delete_animation(int object_id);
PLUGIN_EXTERN int _api__container_get_render_loop_index(int object_id,int *iVal);

PLUGIN_EXTERN int _api__container_face_camera(int object_id);
PLUGIN_EXTERN int _api__container_set_screen_position(int object_id, float pos_x, float pos_y);
PLUGIN_EXTERN int _api__container_get_screen_position(int object_id, float* pos_x, float* pos_y, float* pos_z);
PLUGIN_EXTERN int _api__container_set_screen_size(int object_id, float size_x, float size_y);
PLUGIN_EXTERN int _api__container_get_screen_size(int object_id, float* size_x, float* size_y);
PLUGINFUNC int _api__container_get_2d_screen_data(int object_id,float* pos_x, float* pos_y, 
                                                            float* pos_z,float* size_x, float* size_y,bool bNormlaized);

// call the render function of the container
PLUGIN_EXTERN int _api__container_render(int object_id, bool render_transformation);

// render the geometry only
PLUGIN_EXTERN int _api__container_render_geometry(int object_id, bool render_transformation);
PLUGIN_EXTERN int _api__container_get_drop(int *object_id, int eDrop,  int ,  int y,float *fDistance);
PLUGIN_EXTERN int _api__container_set_force_calculate_matrix(int object_id);

PLUGIN_EXTERN int _api__container_set_sort_order(int object_id, int order);
PLUGIN_EXTERN int _api__container_get_sort_order(int object_id, int *order);

PLUGIN_EXTERN int _api__container_set_cursor_pos(int object_id, int value);
PLUGIN_EXTERN int _api__container_get_cursor_pos(int object_id, int *value);



PLUGIN_EXTERN int _api__container_set_pickable_options(int object_id, int value);
PLUGIN_EXTERN int _api__container_get_pickable_options(int object_id, int *value);


PLUGIN_EXTERN  int _api__container_set_have_sub_selection(int object_id, bool  value);
PLUGIN_EXTERN  int _api__container_get_have_sub_selection(int object_id, bool  *value);
PLUGIN_EXTERN  int _api__container_set_sub_selection_range(int object_id, int is , int iE);
PLUGIN_EXTERN  int _api__container_get_sub_selection_range(int object_id, int *is , int *iE);
PLUGIN_EXTERN  int _api__container_get_bounding_box_selection_scale(int object_id, float *fX,float *fY);
PLUGIN_EXTERN  int _api__container_set_bounding_box_selection_scale(int object_id, float fX, float fY);
PLUGIN_EXTERN  int _api__container_set_columnar(int object_id, bool bVal );
PLUGIN_EXTERN  int _api__container_get_columnar(int object_id, bool *bVal );
PLUGIN_EXTERN  int _api__container_set_RTL_write(int object_id, bool bVal );
PLUGIN_EXTERN  int _api__container_get_RTL_write(int object_id, bool *bVal );
PLUGIN_EXTERN  int _api__container_set_have_multi_selection(int object_id, bool bVal );
PLUGIN_EXTERN  int _api__container_get_have_multi_selection(int object_id, bool *bVal );



PLUGIN_EXTERN int _api__container_get_shader(int object_id, int* value);
PLUGIN_EXTERN int _api__container_get_shader_by_name(int object_id, int* value, const char* name);
PLUGIN_EXTERN int _api__container_create_shader(int object_id, char* value);



// VIZ_POSITION
PLUGIN_EXTERN int _api__set_position(int object_id, float x, float y, float z);
PLUGIN_EXTERN int _api__get_position(int object_id, float *x, float *y, float *z);
PLUGIN_EXTERN int _api__position_get_animation(int object_id, int* anim);
PLUGIN_EXTERN int _api__position_create_animation(int object_id);
PLUGIN_EXTERN int _api__position_delete_animation(int object_id);

// ROTATION
PLUGIN_EXTERN int _api__set_rotation(int object_id, float x, float y, float z);
PLUGIN_EXTERN int _api__get_rotation(int object_id, float *x, float *y, float *z);
PLUGIN_EXTERN int _api__rotation_get_animation(int object_id, int* anim);
PLUGIN_EXTERN int _api__rotation_create_animation(int object_id);
PLUGIN_EXTERN int _api__rotation_delete_animation(int object_id);

// SCALING
PLUGIN_EXTERN int _api__set_scaling(int object_id, float x, float y, float z);
PLUGIN_EXTERN int _api__get_scaling(int object_id, float *x, float *y, float *z);
PLUGIN_EXTERN int _api__scaling_get_animation(int object_id, int* anim);
PLUGIN_EXTERN int _api__scaling_create_animation(int object_id);
PLUGIN_EXTERN int _api__scaling_delete_animation(int object_id);

// CENTER
PLUGIN_EXTERN int _api__set_center(int object_id, float x, float y, float z);
PLUGIN_EXTERN int _api__get_center(int object_id, float *x, float *y, float *z);

// IMAGE
PLUGIN_EXTERN int _api__get_image_objectid(char* location);
PLUGIN_EXTERN int _api__image_reload(int object_id);
PLUGIN_EXTERN int _api__image_close(int object_id);
PLUGIN_EXTERN int _api__set_image_pixel(int object_id, int x, int y, unsigned long color);
PLUGIN_EXTERN int _api__get_image_pixel(int object_id, int x, int y, unsigned long *color);
PLUGIN_EXTERN int _api__get_image_size(int object_id, int *x, int *y);
PLUGIN_EXTERN int _api__get_image_data(int object_id, unsigned char **data);
PLUGIN_EXTERN int _api__get_image_format(int object_id, int *format);
PLUGIN_EXTERN int _api__rebuild_texture(int object_id);
PLUGIN_EXTERN int _api__copy_image(int object_id);
PLUGIN_EXTERN int _api__crop_image(int object_id, int left, int right, int up, int down);
PLUGIN_EXTERN int _api__scale_image(int object_id, int x, int y);
PLUGIN_EXTERN int _api__blur_image(int object_id, float value);
PLUGIN_EXTERN int _api__flip_image(int object_id, char how);
PLUGIN_EXTERN int _api__image_subtexload(int object_id, int level, int xoffset, int yoffset, int width, int height, int format, int type, void *pixels);

PLUGIN_EXTERN int _api__get_image_chromakey(int object_id, bool *value);
PLUGIN_EXTERN int _api__set_image_chromakey(int object_id, bool value);
PLUGIN_EXTERN int _api__get_image_chromakey_params(int object_id, float *params);
PLUGIN_EXTERN int _api__set_image_chromakey_params(int object_id, float *params);

PLUGIN_EXTERN int _api__get_image_load_scale(int object_id, float scale[4]);
PLUGIN_EXTERN int _api__set_image_load_scale(int object_id, float scale[4]);
PLUGIN_EXTERN int _api__get_image_load_bias(int object_id, float bias[4]);
PLUGIN_EXTERN int _api__set_image_load_bias(int object_id, float bias[4]);


PLUGIN_EXTERN int _api__get_image_name(int object_id, char **value);
PLUGIN_EXTERN int _api__get_image_location(int object_id, char **value);
PLUGIN_EXTERN int _api__image_set_subtexload(int object_id, int xStart, int xEnd, int yStart, int yEnd);
PLUGIN_EXTERN int _api__create_image(int object_id,int width , int height,int format);
PLUGIN_EXTERN int _api__create_image_from_file(const char* file_name);
PLUGIN_EXTERN int _api__create_image_from_memory(const void* buffer, unsigned long size);
PLUGIN_EXTERN int _api__set_image_format(int object_id,int  format);
PLUGIN_EXTERN int _api__set_image_size(int object_id,int width , int height);
PLUGIN_EXTERN int _api__save_image(int object_id,const char* location);
PLUGIN_EXTERN bool _api__image_geo_llz2rs(int object_id, 
                        double latitude, double longitude, double height, float& x, float& y,float& z);
PLUGIN_EXTERN bool _api__image_geo_rs2llz(int object_id, 
                        float x, float y, float z, double& longitude, double& latitude, double& height);
PLUGIN_EXTERN bool _api__image_geo_llz2rsNormalized(int object_id, 
                        double latitude, double longitude, double height, float& x, float& y,float& z);
PLUGIN_EXTERN bool _api__image_geo_rs2llzNormalized(int object_id, 
                        float x, float y, float z, double& longitude, double& latitude, double& height);
PLUGIN_EXTERN bool _api__image_geo_llz2rsModel(int object_id, 
                        double latitude, double longitude, double height, float& x, float& y,float& z);
PLUGIN_EXTERN bool _api__image_geo_rs2llzModel(int object_id, 
                        float x, float y, float z, double& longitude, double& latitude, double& height);
PLUGIN_EXTERN bool _api__image_is_geo_data(int object_id);
PLUGIN_EXTERN bool _api__image_geo_get_bbox(int object_id, 
                        float& minx, float& maxx, float& miny, float& maxy);
PLUGIN_EXTERN bool _api__image_geo_viz_custom_cmd(int object_id, long cmd, 
                        int index, double& x, double& y, double& lon, double& lat, long& status);
PLUGIN_EXTERN int _api__image_get_georef(int object_id, int *value);
PLUGIN_EXTERN int _api__image_set_georef(int object_id, int value);
PLUGIN_EXTERN int _api__image_create_georef(int object_id);
PLUGIN_EXTERN int _api__image_delete_georef(int object_id);

PLUGIN_EXTERN int _api__image_set_must_update_external(int object_id, bool val );
PLUGIN_EXTERN int _api__image_delete_image(int *object_id );
PLUGIN_EXTERN int _api__image_set_update_external(int object_id, bool val );


PLUGIN_EXTERN int _api__image_get_force_free_image_data_after_define(int object_id,bool *bVal);
PLUGIN_EXTERN int _api__image_set_force_free_image_data_after_define(int object_id,bool bVal);
PLUGIN_EXTERN int _api__image_set_compression_level(int object_id,int iVal);
PLUGIN_EXTERN int _api__image_get_compression_level(int object_id,int *iVal);






PLUGIN_EXTERN int _api__image_set_subScene_scene(int object_id, int val );
PLUGIN_EXTERN int _api__image_set_subScene_scene_by_name(int object_id, const char * chScene );
PLUGIN_EXTERN int _api__image_get_subScene_scene(int object_id, int *val );
PLUGIN_EXTERN int _api__image_get_is_subScene(int object_id );
PLUGIN_EXTERN int _api__image_get_subScene_type(int object_id, int *val );
PLUGIN_EXTERN int _api__image_set_subScene_type(int object_id, int val );
PLUGIN_EXTERN int _api__image_get_subScene_camera_type(int object_id, int *val );
PLUGIN_EXTERN int _api__image_set_subScene_camera_type(int object_id, int val );
PLUGIN_EXTERN int _api__image_set_viewPort_active(int object_id,int iViewId , bool bActive);
PLUGIN_EXTERN int _api__image_set_viewPort_position(int object_id, int iViewId ,int iX,int iY );
PLUGIN_EXTERN int _api__image_set_viewPort_size(int object_id, int iViewId ,int iWidth,int iHeight );
PLUGIN_EXTERN int _api__image_set_viewPort_camera(int object_id, int iViewId ,int iCamera);
PLUGIN_EXTERN int _api__image_set_viewPort_camera_rot_offsets(int object_id, int iViewId,float fPanOffset,float fTiltOffset,float fRollOffset);
PLUGIN_EXTERN int _api__image_set_viewPort_camera_pos_offsets(int object_id, int iViewId,float fXMove,float fYMove ,float fZMove);
PLUGIN_EXTERN int _api__image_set_viewPort_camera_center_offsets(int object_id, int iViewId,float fXMove,float fYMove );
PLUGIN_EXTERN int _api__image_set_viewPort_camera_full(int object_id, int iViewId ,int iCamera,
                    float fPanOffset,float fTiltOffset,float fRollOffset,float fXMove,float fYMove ,float fZMove);


PLUGIN_EXTERN int  _api__image_set_subScene_render( int object_id);
PLUGIN_EXTERN int  _api__image_set_subScene_size( int object_id,int  x, int y);
PLUGIN_EXTERN int  _api__image_set_subScene_renderMode(int  object_id,int eMode);
PLUGIN_EXTERN int  _api__image_get_subScene_size(int  object_id,int *x,int  *y);
PLUGIN_EXTERN int  _api__image_get_subScene_renderMode( int object_id,int *eMode);
PLUGIN_EXTERN int  _api__image_set_dynamic( int object_id,int eType);
PLUGIN_EXTERN int  _api__image_get_dynamic( int object_id,int *eType);
PLUGIN_EXTERN int  _api__image_set_subScene_camera_offsets(int object_id,float fWidth ,float fheight , float fPosX , float fPosY );
PLUGIN_EXTERN int  _api__image_get_subScene_camera_offsets(int object_id,float *fWidth, float *fheight , float *fPosX , float *fPosY );
PLUGIN_EXTERN int  _api__image_set_subScene_use_camera_offsets(int object_id,int  iVal );
PLUGIN_EXTERN int  _api__image_get_subScene_use_camera_offsets(int object_id,int  *iVal );
PLUGIN_EXTERN int  _api__image_set_pre_callback(int object_id,void* p , void * preData);
PLUGIN_EXTERN int  _api__image_set_post_callback(int object_id,void* p , void * preData);




// FONT
PLUGIN_EXTERN int _api__get_font_objectid(char* location);
PLUGIN_EXTERN int _api__font_reload(int object_id);
PLUGIN_EXTERN int _api__font_close(int object_id);
PLUGIN_EXTERN int _api__get_font_char_name(int object_id, int character, const char** name);
PLUGIN_EXTERN int _api__get_font_char_used(int object_id, int character, bool* value);
PLUGIN_EXTERN int _api__get_font_char_advance(int object_id, int character, float* value);
PLUGIN_EXTERN int _api__get_font_char_width(int object_id, int character, float* value);
PLUGIN_EXTERN int _api__get_font_char_height(int object_id, int character, float* value);
PLUGIN_EXTERN int _api__get_font_char_kerning(int object_id, int character1, int character2, float* value);
PLUGIN_EXTERN int _api__set_font_char_kerning(int object_id, int character1, int character2, float value);
PLUGIN_EXTERN int _api__get_font_bounding_box(int object_id,float *llx,float *lly,float *urx,float *ury);
PLUGIN_EXTERN int _api__get_font_geomod(int object_id, int geom_type, int lod, int character, void*& object);
PLUGIN_EXTERN int _api__get_font_get_char_index(int object_id, int character, int *index);





// ALPHA
PLUGIN_EXTERN int _api__set_alpha(int object_id, float value);
PLUGIN_EXTERN int _api__get_alpha(int object_id, float *value);

// KEY
PLUGIN_EXTERN int _api__set_key_use_rgb(int object_id, int value);
PLUGIN_EXTERN int _api__get_key_use_rgb(int object_id, int *value);
PLUGIN_EXTERN int _api__set_key_use_key(int object_id, int value);
PLUGIN_EXTERN int _api__get_key_use_key(int object_id, int *value);
PLUGIN_EXTERN int _api__set_key_automatic_alpha(int object_id, int value);
PLUGIN_EXTERN int _api__get_key_automatic_alpha(int object_id, int *value);
PLUGIN_EXTERN int _api__set_key_alpha(int object_id, float value);
PLUGIN_EXTERN int _api__get_key_alpha(int object_id, float *value);

// MATERIAL
PLUGIN_EXTERN int _api__set_material_enlighted(int object_id, int value);
PLUGIN_EXTERN int _api__get_material_enlighted(int object_id, int *value);
PLUGIN_EXTERN int _api__set_material_color(int object_id, unsigned long value);
PLUGIN_EXTERN int _api__get_material_color(int object_id, unsigned long *value);
PLUGIN_EXTERN int _api__set_material_ambient(int object_id, unsigned long value);
PLUGIN_EXTERN int _api__get_material_ambient(int object_id, unsigned long *value);
PLUGIN_EXTERN int _api__set_material_diffuse(int object_id, unsigned long value);
PLUGIN_EXTERN int _api__get_material_diffuse(int object_id, unsigned long *value);
PLUGIN_EXTERN int _api__set_material_specular(int object_id, unsigned long value);
PLUGIN_EXTERN int _api__get_material_specular(int object_id, unsigned long *value);
PLUGIN_EXTERN int _api__set_material_emission(int object_id, unsigned long value);
PLUGIN_EXTERN int _api__get_material_emission(int object_id, unsigned long *value);
PLUGIN_EXTERN int _api__set_material_alpha(int object_id, float value);
PLUGIN_EXTERN int _api__get_material_alpha(int object_id, float *value);
PLUGIN_EXTERN int _api__set_material_shininess(int object_id, float value);
PLUGIN_EXTERN int _api__get_material_shininess(int object_id, float *value);
PLUGIN_EXTERN int _api__material_get_animation(int object_id, int* anim);
PLUGIN_EXTERN int _api__material_create_animation(int object_id);
PLUGIN_EXTERN int _api__material_delete_animation(int object_id);

// TEXTURE
PLUGIN_EXTERN int _api__get_texture_map_type(int object_id, int *value);
PLUGIN_EXTERN int _api__set_texture_map_type(int object_id, int value);
PLUGIN_EXTERN int _api__get_texture_env_type(int object_id, int *value);
PLUGIN_EXTERN int _api__set_texture_env_type(int object_id, int value);
PLUGIN_EXTERN int _api__get_texture_qual_type(int object_id, int *value);
PLUGIN_EXTERN int _api__set_texture_qual_type(int object_id, int value);
PLUGIN_EXTERN int _api__get_texture_color_qual_type(int object_id, int *value);
PLUGIN_EXTERN int _api__set_texture_color_qual_type(int object_id, int value);
PLUGIN_EXTERN int _api__get_texture_effect_type(int object_id, int *value);
PLUGIN_EXTERN int _api__set_texture_effect_type(int object_id, int value);
PLUGIN_EXTERN int _api__get_texture_wrap_type(int object_id, int *value);
PLUGIN_EXTERN int _api__set_texture_wrap_type(int object_id, int value);

PLUGIN_EXTERN int _api__get_texture_blend_type(int object_id, int *value);
PLUGIN_EXTERN int _api__set_texture_blend_type(int object_id, int value);


PLUGIN_EXTERN int _api__get_texture_map_pos_x(int object_id, float *value);
PLUGIN_EXTERN int _api__set_texture_map_pos_x(int object_id, float value);
PLUGIN_EXTERN int _api__get_texture_map_pos_y(int object_id, float *value);
PLUGIN_EXTERN int _api__set_texture_map_pos_y(int object_id, float value);

PLUGIN_EXTERN int _api__get_texture_map_rot_x(int object_id, float *value);
PLUGIN_EXTERN int _api__set_texture_map_rot_x(int object_id, float value);
PLUGIN_EXTERN int _api__get_texture_map_rot_y(int object_id, float *value);
PLUGIN_EXTERN int _api__set_texture_map_rot_y(int object_id, float value);
PLUGIN_EXTERN int _api__get_texture_map_rot_z(int object_id, float *value);
PLUGIN_EXTERN int _api__set_texture_map_rot_z(int object_id, float value);

PLUGIN_EXTERN int _api__get_texture_map_scale_x(int object_id, float *value);
PLUGIN_EXTERN int _api__set_texture_map_scale_x(int object_id, float value);
PLUGIN_EXTERN int _api__get_texture_map_scale_y(int object_id, float *value);
PLUGIN_EXTERN int _api__set_texture_map_scale_y(int object_id, float value);

PLUGIN_EXTERN int _api__get_texture_blend_value(int object_id, float *value);
PLUGIN_EXTERN int _api__set_texture_blend_value(int object_id, float value);

PLUGIN_EXTERN int _api__get_texture_effect_value(int object_id, float *value);
PLUGIN_EXTERN int _api__set_texture_effect_value(int object_id, float value);

PLUGIN_EXTERN int _api__get_texture_image_width(int object_id, int *value);
PLUGIN_EXTERN int _api__get_texture_image_height(int object_id, int *value);
PLUGIN_EXTERN int _api__set_texture_image_size(int object_id, int width, int height);
PLUGIN_EXTERN int _api__set_texture_image_from_location(int object_id, char* location);
PLUGIN_EXTERN int _api__set_texture_image_from_image(int object_id, int image_object_id);
PLUGIN_EXTERN int _api__get_texture_image(int object_id, int *value);
PLUGIN_EXTERN int _api__set_texture_image2_from_image(int object_id, int image_object_id);
PLUGIN_EXTERN int _api__reset_texture_image2(int object_id);
PLUGIN_EXTERN int _api__get_texture_image2(int object_id, int *value);


PLUGIN_EXTERN int _api__draw_texture(int object_id,float cur_texcoord_scale, float load_bias_s, float load_bias_t);
PLUGIN_EXTERN int _api__texture_set_optimize(int object_id, int val); 
PLUGIN_EXTERN int _api__get_texture_matrix(int object_id, float* value);
PLUGIN_EXTERN int _api__texture_create_texture(int *object_id, int image);
PLUGIN_EXTERN int _api__texture_delete_texture(int *object_id);
PLUGIN_EXTERN int _api__texture__subtexload3D(int object_id,int which, int level, int xoffset, int yoffset, int width, int height,void *pixels);

PLUGIN_EXTERN int _api__texture_get_animation(int object_id, int* anim);
PLUGIN_EXTERN int _api__texture_create_animation(int object_id);
PLUGIN_EXTERN int _api__texture_delete_animation(int object_id);
PLUGIN_EXTERN int _api__texture_set_compression(int object_id, int val);
PLUGIN_EXTERN int _api__texture_get_compression(int object_id, int* val);



// CAMERA
PLUGIN_EXTERN int _api__camera_copy_properties(int object_id, int value);
PLUGIN_EXTERN int _api__get_camera_edited(int object_id, bool *value);
PLUGIN_EXTERN int _api__get_camera_view(int object_id, int* value);
PLUGIN_EXTERN int _api__set_camera_view(int object_id, int value);
PLUGIN_EXTERN int _api__get_camera_position(int object_id, int* value);
PLUGIN_EXTERN int _api__get_camera_position_ext(int object_id, int* value);
PLUGIN_EXTERN int _api__set_camera_position(int object_id, int value);
PLUGIN_EXTERN int _api__get_camera_direction(int object_id, int* value);
PLUGIN_EXTERN int _api__set_camera_direction(int object_id, int value);
PLUGIN_EXTERN int _api__get_camera_pan(int object_id, float *value);
PLUGIN_EXTERN int _api__get_camera_pan_ext(int object_id, float *value);
PLUGIN_EXTERN int _api__set_camera_pan(int object_id, float value);
PLUGIN_EXTERN int _api__get_camera_tilt(int object_id, float *value);
PLUGIN_EXTERN int _api__get_camera_tilt_ext(int object_id, float *value);
PLUGIN_EXTERN int _api__set_camera_tilt(int object_id, float value);
PLUGIN_EXTERN int _api__get_camera_twist(int object_id, float *value);
PLUGIN_EXTERN int _api__get_camera_twist_ext(int object_id, float *value);
PLUGIN_EXTERN int _api__set_camera_twist(int object_id, float value);
PLUGIN_EXTERN int _api__get_camera_fovx(int object_id, float *value);
PLUGIN_EXTERN int _api__get_camera_fovx_ext(int object_id, float *value);
PLUGIN_EXTERN int _api__set_camera_fovx(int object_id, float value);
PLUGIN_EXTERN int _api__get_camera_fovy(int object_id, float *value);
PLUGIN_EXTERN int _api__get_camera_fovy_ext(int object_id, float *value);
PLUGIN_EXTERN int _api__set_camera_fovy(int object_id, float value);
PLUGIN_EXTERN int _api__get_camera_cx(int object_id, float *value);
PLUGIN_EXTERN int _api__get_camera_cx_ext(int object_id, float *value);
PLUGIN_EXTERN int _api__set_camera_cx(int object_id, float value);
PLUGIN_EXTERN int _api__get_camera_cy(int object_id, float *value);
PLUGIN_EXTERN int _api__get_camera_cy_ext(int object_id, float *value);
PLUGIN_EXTERN int _api__set_camera_cy(int object_id, float value);
PLUGIN_EXTERN int _api__get_camera_decouple_external(int object_id, bool *value);
PLUGIN_EXTERN int _api__set_camera_decouple_external(int object_id, bool value);
PLUGIN_EXTERN int _api__get_camera_external_active(int object_id, bool *value);
PLUGIN_EXTERN int _api__set_camera_external_active(int object_id, bool value);
PLUGIN_EXTERN int _api__get_camera_pos_tracking(int object_id, int* value);
PLUGIN_EXTERN int _api__set_camera_pos_tracking(int object_id, int value);
PLUGIN_EXTERN int _api__get_camera_rot_tracking(int object_id, int* value);
PLUGIN_EXTERN int _api__set_camera_rot_tracking(int object_id, int value);
PLUGIN_EXTERN int _api__get_camera_pos_tracking_active(int object_id, int* value);
PLUGIN_EXTERN int _api__set_camera_pos_tracking_active(int object_id, int value);
PLUGIN_EXTERN int _api__set_camera_pos_tracking_reset(int object_id);
PLUGIN_EXTERN int _api__get_camera_rot_tracking_active(int object_id, int* value);
PLUGIN_EXTERN int _api__set_camera_rot_tracking_active(int object_id, int value);
PLUGIN_EXTERN int _api__set_camera_rot_tracking_reset(int object_id);
PLUGIN_EXTERN int _api__set_camera_focal_plane(int object_id, float value);
PLUGIN_EXTERN int _api__get_camera_focal_plane(int object_id, float *value);
PLUGIN_EXTERN int _api__get_camera_matrix(int object_id, float* value);
PLUGIN_EXTERN int _api__get_camera_view_matrix(int object_id, float* value);
PLUGIN_EXTERN int _api__set_camera_view_matrix(int object_id, float* value);
PLUGIN_EXTERN int _api__get_camera_projection_matrix(int object_id, float* value);
PLUGIN_EXTERN int _api__set_camera_frustum(int object_id, float l, float r, float b, float t);
PLUGIN_EXTERN int _api__get_camera_frustum(int object_id, float* l, float* r, float* b, float* t);
PLUGIN_EXTERN int _api__camera_enable_recompute_matrices(int object_id, bool b);
PLUGIN_EXTERN int _api__camera_recompute_matrices_now(int object_id);
// out of focus stuff
PLUGIN_EXTERN int _api_camera_get_tracking_remote_focus_active(int object_id, bool *val );
PLUGIN_EXTERN int _api_camera_set_tracking_remote_focus_active( int object_id, bool val );
PLUGIN_EXTERN int _api_camera_get_link_fov_to_focus_blur(int object_id, bool *val );
PLUGIN_EXTERN int _api_camera_set_link_fov_to_focus_blur( int object_id, bool val );
PLUGIN_EXTERN int _api_camera_get_focal_plane_near(int object_id, float *val );
PLUGIN_EXTERN int _api_camera_set_focal_plane_near(int object_id, float val );
PLUGIN_EXTERN int _api_camera_get_focal_plane_far(int object_id, float *val );
PLUGIN_EXTERN int _api_camera_set_focal_plane_far(int object_id, float val );
PLUGIN_EXTERN int _api_camera_get_focal_range_near(int object_id, float *val );
PLUGIN_EXTERN int _api_camera_set_focal_range_near(int object_id, float val );
PLUGIN_EXTERN int _api_camera_get_focal_range_far(int object_id, float *val );
PLUGIN_EXTERN int _api_camera_set_focal_range_far(int object_id, float val );
PLUGIN_EXTERN int _api_camera_get_focal_value(int object_id, float *val );
PLUGIN_EXTERN int _api_camera_set_focal_value(int object_id, float val );
PLUGIN_EXTERN int _api_camera_get_camera_F_stop(int object_id, float *val );
PLUGIN_EXTERN int _api_camera_set_camera_F_Stop(int object_id, float val );
PLUGIN_EXTERN    int _api_camera_get_focal_plane_external(int object_id, float *f);
PLUGIN_EXTERN int _api_camera_get_animation(int object_id, int* anim);
PLUGIN_EXTERN int _api_camera_create_animation(int object_id);
PLUGIN_EXTERN int _api_camera_delete_animation(int object_id);


// LIGHT
PLUGIN_EXTERN int _api__get_light_edited(int object_id, bool *value);
PLUGIN_EXTERN int _api__get_light_active(int object_id, int* value);
PLUGIN_EXTERN int _api__set_light_active(int object_id, int value);
PLUGIN_EXTERN int _api__get_light_type(int object_id, int* value);
PLUGIN_EXTERN int _api__set_light_type(int object_id, int value);
PLUGIN_EXTERN int _api__get_light_position(int object_id, int* value);
PLUGIN_EXTERN int _api__set_light_position(int object_id, int value);
PLUGIN_EXTERN int _api__get_light_rotation(int object_id, int* value);
PLUGIN_EXTERN int _api__set_light_rotation(int object_id, int value);
PLUGIN_EXTERN int _api__get_light_attenuation(int object_id, float *value);
PLUGIN_EXTERN int _api__set_light_attenuation(int object_id, float value);
PLUGIN_EXTERN int _api__get_light_cutoff(int object_id, float *value);
PLUGIN_EXTERN int _api__set_light_cutoff(int object_id, float value);
PLUGIN_EXTERN int _api__get_light_color(int object_id, int* value);
PLUGIN_EXTERN int _api__set_light_color(int object_id, int value);
PLUGIN_EXTERN int _api__get_light_pos_tracking(int object_id, int* value);
PLUGIN_EXTERN int _api__set_light_pos_tracking(int object_id, int value);
PLUGIN_EXTERN int _api__get_light_rot_tracking(int object_id, int* value);
PLUGIN_EXTERN int _api__set_light_rot_tracking(int object_id, int value);
PLUGIN_EXTERN int _api__get_light_pos_tracking_active(int object_id, int* value);
PLUGIN_EXTERN int _api__set_light_pos_tracking_active(int object_id, int value);
PLUGIN_EXTERN int _api__set_light_pos_tracking_reset(int object_id);
PLUGIN_EXTERN int _api__get_light_rot_tracking_active(int object_id, int* value);
PLUGIN_EXTERN int _api__set_light_rot_tracking_active(int object_id, int value);
PLUGIN_EXTERN int _api__set_light_rot_tracking_reset(int object_id);
PLUGIN_EXTERN int _api__light_get_animation(int object_id, int* anim);
PLUGIN_EXTERN int _api__light_create_animation(int object_id);
PLUGIN_EXTERN int _api__light_delete_animation(int object_id);

// SCENE
PLUGIN_EXTERN int _api__get_scene_background_color(int object_id, int* value);
PLUGIN_EXTERN int _api__set_scene_background_color(int object_id, int value);
PLUGIN_EXTERN int _api__get_scene_background_image(int object_id, int* value);
PLUGIN_EXTERN int _api__set_scene_background_image(int object_id, int value);
PLUGIN_EXTERN int _api__get_scene_background_image_active(int object_id, bool* value);
PLUGIN_EXTERN int _api__set_scene_background_image_active(int object_id, bool value);

PLUGIN_EXTERN int _api__get_scene_alpha_clear_value(int object_id, int* value);
PLUGIN_EXTERN int _api__set_scene_alpha_clear_value(int object_id, int value);
PLUGIN_EXTERN int _api__set_scene_background_alpha(int object_id, float value);
PLUGIN_EXTERN int _api__get_scene_video_format(int object_id, int video, int* value);
PLUGIN_EXTERN int _api__set_scene_video_format(int object_id, int video, int value);
PLUGIN_EXTERN int _api__get_scene_video_download(int object_id, int video, int* value);
PLUGIN_EXTERN int _api__set_scene_video_download(int object_id, int video, int value);
PLUGIN_EXTERN int _api__get_scene_current_camera(int object_id, int* value);
PLUGIN_EXTERN int _api__set_scene_current_camera(int object_id, int value);
PLUGIN_EXTERN int _api__scene_redraw();
PLUGIN_EXTERN int _api__get_scene_function(int object_id, int* value, char* function_name);
PLUGIN_EXTERN int _api__set_scene_auto_key_active(bool value);
PLUGIN_EXTERN int _api__get_scene_auto_key_active(bool* value);
PLUGIN_EXTERN int _api__set_scene_auto_key_position(float x, float y, float z);
PLUGIN_EXTERN int _api__get_scene_auto_key_position(float* x, float* y, float* z);
PLUGIN_EXTERN int _api__scene_has_root (int object_id);
PLUGIN_EXTERN int _api__scene_create_root (int object_id);
PLUGIN_EXTERN int _api__scene_get_root (int object_id, int &container_id);
PLUGIN_EXTERN int _api__scene_get_container (int object_id, const char * name ,int &container_id);

PLUGIN_EXTERN int _api__scene_get_name (int object_id, const char** name);
PLUGIN_EXTERN int _api__scene_get_saved_name (int object_id, const char** name);

PLUGIN_EXTERN int _api__scene_create_function(int object_id, char* value);
PLUGIN_EXTERN int _api__scene_delete_function(int object_id, char* value);

PLUGIN_EXTERN int _api__scene_s2v_get_index(int object_id, int *index);
PLUGIN_EXTERN int _api__scene_s2v_set_index(int object_id, const int index);
PLUGIN_EXTERN int _api__scene_s2v_get_rot(int object_id, const int index, float *rot);
PLUGIN_EXTERN int _api__scene_s2v_set_rot(int object_id, const int index, float rot);
PLUGIN_EXTERN int _api__scene_s2v_get_pos(int object_id, const int index, float *x, float *y, float *z);
PLUGIN_EXTERN int _api__scene_s2v_set_pos(int object_id, const int index, float x, float y, float z);
PLUGIN_EXTERN int _api__scene_s2v_get_center(int object_id, const int index, float *x, float *y, float *z);
PLUGIN_EXTERN int _api__scene_s2v_set_center(int object_id, const int index, float x, float y, float z);
PLUGIN_EXTERN int _api__scene_s2v_get_name(int object_id, const int index, const char **name);
PLUGIN_EXTERN int _api__scene_s2v_set_name(int object_id, const int index, const char *name);

PLUGIN_EXTERN int _api__scene_set_culling(int object_id, bool value);
PLUGIN_EXTERN int _api__scene_get_culling(int object_id, bool *value);
PLUGIN_EXTERN int _api__scene_set_zsort(int object_id, int transp_mode, int opaque_mode);
PLUGIN_EXTERN int _api__scene_get_zsort(int object_id, int *transp_mode, int *opaque_mode);
PLUGIN_EXTERN int _api__scene_get_zsort_order_tolerance(int object_id, float *tolerance);
PLUGIN_EXTERN int _api__scene_set_zsort_order_tolerance(int object_id,float tolerance);

PLUGIN_EXTERN int _api__scene_set_sort_priority_list(int object_id, int *plist);
PLUGIN_EXTERN int _api__scene_get_sort_priority_list(int object_id, int *plist);

PLUGIN_EXTERN int _api__scene_set_depth_buffer_state(int object_id, bool value);
PLUGIN_EXTERN int _api__scene_get_depth_buffer_state(int object_id, bool *value);

PLUGIN_EXTERN int _api__scene_set_use_relevant_area(int object_id, bool value);
PLUGIN_EXTERN int _api__scene_get_use_relevant_area(int object_id, bool *value);
PLUGIN_EXTERN int _api__scene_set_relevant_area(int object_id, float x0, float y0, float x1, float y1);
PLUGIN_EXTERN int _api__scene_get_relevant_area(int object_id, float *x0, float *y0, float *x1, float *y1);
PLUGIN_EXTERN int _api__scene_get_camera(int object_id, int* value, int witch);
PLUGIN_EXTERN int _api__scene_get_stage(int object_id, int* value);
PLUGIN_EXTERN int _api__scene_set_edited_container(int object_id, int value);
PLUGIN_EXTERN int _api__scene_get_edited_container(int object_id, int *value);
PLUGIN_EXTERN int _api__scene_set_camera_near(int object_id, float fValue);
PLUGIN_EXTERN int _api__scene_set_camera_far(int object_id, float fValue);
PLUGIN_EXTERN int _api__scene_get_camera_near(int object_id, float *fValue);
PLUGIN_EXTERN int _api__scene_get_camera_far(int object_id, float *fValue);
PLUGIN_EXTERN int _api__scene_set_changed(int object_id);
PLUGIN_EXTERN int _api__scene_snap(int object_id);
PLUGIN_EXTERN int _api__scene_recall(int object_id);






// PLUGIN_PARAMETER
PLUGIN_EXTERN int _api__set_plugin_parameter(char* plugin_name, char* plugin_field, 
                                             int* data_type, int* byte_offset, int* max, int* min);
PLUGIN_EXTERN int _api__set_plugin_parameter_2(char* plugin_name, char* plugin_field, 
                                             int* data_type, int* byte_offset, int* max, int* min,int* iId, bool *bNotify);

PLUGIN_EXTERN int _api__get_plugin_parameter_fields_count(char* plugin_name, int* nFields);
PLUGIN_EXTERN int _api__get_plugin_parameter_fields(char* plugin_name, char* pNames[], int nLimit, int* nItems);

PLUGIN_EXTERN int _api__print_plugin_parameter_all();
PLUGIN_EXTERN int _api__print_plugin_parameter(char* plugin_name);


// GEOMETRY_MODIFIER
PLUGIN_EXTERN void _api__geomod_init(void* object);
PLUGIN_EXTERN void _api__geomod_get_info(void* object, int& numVertices, int& numMeshes, bool& hasNormals, bool& hasTexCoords, bool& hasColors);
PLUGIN_EXTERN void _api__geomod_goto_mesh(void* object, int nmesh, float*& meshPtr);
PLUGIN_EXTERN void _api__geomod_next_mesh(void* object, float*& meshPtr);
PLUGIN_EXTERN void _api__geomod_get_mesh_type(void* object, float* meshPtr, int& meshType);
PLUGIN_EXTERN void _api__geomod_get_num_mesh_verices(void* object, float* meshPtr, int& numVertices);
PLUGIN_EXTERN void _api__geomod_goto_vertex(void* object, float* meshPtr, int nvertex, float*& vertexPtr);
PLUGIN_EXTERN void _api__geomod_next_vertex(void* object, float* meshPtr, float*& vertexPtr);
PLUGIN_EXTERN void _api__geomod_get_vertex(void* object, float* vertexPtr, float& x, float& y, float& z);
PLUGIN_EXTERN void _api__geomod_get_vertices(void* object, float* vertexPtr, int numVertices, float* vertices);
PLUGIN_EXTERN void _api__geomod_set_vertex(void* object, float* vertexPtr, float x, float y, float z);
PLUGIN_EXTERN void _api__geomod_set_vertices(void* object, float* vertexPtr, int numVertices, float* vertices);
PLUGIN_EXTERN void _api__geomod_get_normal(void* object, float* vertexPtr, float& x, float& y, float& z);
PLUGIN_EXTERN void _api__geomod_get_normals(void* object, float* vertexPtr, int numNormals, float* normals);
PLUGIN_EXTERN void _api__geomod_set_normal(void* object, float* vertexPtr, float x, float y, float z);
PLUGIN_EXTERN void _api__geomod_set_normals(void* object, float* vertexPtr, int numNormals, float* normals);
PLUGIN_EXTERN void _api__geomod_get_tex_coord(void* object, float* vertexPtr, float& s, float& t);
PLUGIN_EXTERN void _api__geomod_get_tex_coords(void* object, float* vertexPtr, int numTexCoords, float* texCoords);
PLUGIN_EXTERN void _api__geomod_set_tex_coord(void* object, float* vertexPtr, float s, float t);
PLUGIN_EXTERN void _api__geomod_set_tex_coords(void* object, float* vertexPtr, int numTexCoords, float* texCoords);;
PLUGIN_EXTERN void _api__geomod_get_color(void* object, float* vertexPtr, unsigned long int& color);
PLUGIN_EXTERN void _api__geomod_get_colors(void* object, float* vertexPtr, int numColors, unsigned long int* colors);
PLUGIN_EXTERN void _api__geomod_set_color(void* object, float* vertexPtr, unsigned long int color);
PLUGIN_EXTERN void _api__geomod_set_colors(void* object, float* vertexPtr, int numColors, unsigned long int* colors);


// GEOMETRY
PLUGIN_EXTERN int _api__set_geom_params(int object_id, int data_type, char* name, int offset, void* data, int max, int min );
PLUGIN_EXTERN int _api__set_geom_params_2(int object_id, int data_type, char* name, int offset, void* data, int max, int min ,int iId, bool bNotify);
PLUGIN_EXTERN int _api__get_geom_params(int object_id, int data_type, char* name, int offset, void* data);
PLUGIN_EXTERN int _api__set_geom_params_plugin(GEOMETRY* geom, int data_type, char* name, int offset, void* data, int max, int min ,int iId, bool bNotify);
PLUGIN_EXTERN int _api__set_geom_params_text  (GEOMETRY* geom, int data_type, char* name, int offset, void* data);
PLUGIN_EXTERN int _api__get_geom_params_plugin(GEOMETRY* geom, int data_type, char* name, int offset, void* data);
PLUGIN_EXTERN int _api__get_geom_params_text  (GEOMETRY* geom, int data_type, char* name, int offset, void* data);
PLUGIN_EXTERN int _api__get_geom_type(int object_id, char **type);
PLUGIN_EXTERN int _api__set_geom_changed(int object_id);
PLUGIN_EXTERN int _api__rebuild_geom(int object_id);
PLUGIN_EXTERN int _api__set_geom_texcoord_scale(int object_id, float scale);
PLUGIN_EXTERN int _api__get_geom_texcoord_scale(int object_id, float *scale);
PLUGIN_EXTERN int _api__geometry_get_animation(int object_id, int* anim);
PLUGIN_EXTERN int _api__geometry_create_animation(int object_id);
PLUGIN_EXTERN int _api__geometry_delete_animation(int object_id);
PLUGIN_EXTERN int _api__geometry_get_build_count(int object_id, int * build_count);


PLUGIN_EXTERN int _api__get_text_property(int object_id, int index, int access_mask, bool *center_changes_pos, float* kerning, 
                                          int* alpha_mode, int* color_mode, int* position_mode, int* rotation_mode, int* scaling_mode, int* center_mode, 
                                          float* alpha, float* color_r, float* color_g, float* color_b, float* pos, float* rot, float* sca, float* cen,
                                          float* ori_pos,float *bottomLeftCorner,float * topRightCorner,int *char_unicode);
PLUGIN_EXTERN int _api__set_text_property(int object_id, int index, int access_mask, bool center_changes_pos, float kerning,
                                          int alpha_mode, int color_mode, int position_mode, int rotation_mode, int scaling_mode, int center_mode, 
                                          float alpha, float color_r, float color_g, float color_b, float* pos, float* rot, float* sca, float* cen, float* ori_pos);
PLUGIN_EXTERN int _api__set_geom_detail_or_fontstyle(int object_id, int value);

PLUGIN_EXTERN int _api__get_geom_detail(int object_id, int *value);

PLUGIN_EXTERN int _api__geom_dispatcher(int object_id, unsigned long msg, unsigned long param, unsigned long& ret);
PLUGIN_EXTERN int _api__get_geom_geomod(int object_id, int geom_type, int lod, void*& object);

PLUGIN_EXTERN int _api_get_geom_bounding_box(int object_id, float* lbb_x, float* lbb_y, float* lbb_z, float* rtf_x, float* rtf_y, float* rtf_z);


// FUNCTION
PLUGIN_EXTERN int _api__set_function_params(int object_id, int data_type, char* name, int offset, void* data, int max, int min );
PLUGIN_EXTERN int _api__set_function_params_2(int object_id, int data_type, char* name, int offset, void* data, int max, int min ,int iId, bool bNotify);
PLUGIN_EXTERN int _api__get_function_params(int object_id, int data_type, char* name, int offset, void* data);
PLUGIN_EXTERN int _api__get_function_dataptr(int object_id, void** ptr);
PLUGIN_EXTERN int _api__get_function_type(int object_id, char **type);
PLUGIN_EXTERN int _api__function_dispatcher(int object_id, unsigned long msg, unsigned long param, unsigned long& ret);
PLUGIN_EXTERN int _api__function_get_animation(int object_id, int* anim);
PLUGIN_EXTERN int _api__function_create_animation(int object_id);
PLUGIN_EXTERN int _api__function_delete_animation(int object_id);


// GUI_COMMANDS
PLUGIN_EXTERN int _api__gui_tree_editor_update();
PLUGIN_EXTERN int _api__gui_container_editor_update(int object_id);
PLUGIN_EXTERN int _api__gui_container_editor_recompute(int object_id);
PLUGIN_EXTERN int _api__gui_container_set_open(int object_id, bool value);
PLUGIN_EXTERN int _api__gui_container_get_open(int object_id, bool* value);
PLUGIN_EXTERN int _api__gui_send_error_msg(char* msg);
PLUGIN_EXTERN int _api__gui_send_command(char* msg);
PLUGIN_EXTERN int _api__gui_show_working_dialog(char* msg);
PLUGIN_EXTERN int _api__gui_close_working_dialog();

PLUGIN_EXTERN bool _api__plugin_editor_open_embedded_window(const char* title);
PLUGIN_EXTERN void* _api__plugin_editor_get_embedded_window_handle();
PLUGIN_EXTERN bool _api__plugin_editor_close_embedded_window();

// EVEREST
PLUGIN_EXTERN int _api__everest_get_is_on_air(bool* value);
PLUGIN_EXTERN int _api__everest_get_is_nle(bool* value);
PLUGIN_EXTERN int _api__everest_get_is_2nd_device(bool* value);
PLUGIN_EXTERN int _api__everest_get_FontGlobalThreadIsOn(bool* value);
PLUGIN_EXTERN int _api__everest_get_is_use_FontThread(bool* value);
PLUGIN_EXTERN int _api__everest_get_is_post_recording(bool* value);
PLUGIN_EXTERN int _api__everest_get_post_current_time(float* value);
PLUGIN_EXTERN int _api__everest_get_icon(const char* command, unsigned char** answer);
PLUGIN_EXTERN int _api__everest_send_command(const char* command, const char** answer);
PLUGIN_EXTERN int _api__everest_send_answer(const char* msg);
PLUGIN_EXTERN int _api__everest_send_error(const char* msg);
PLUGIN_EXTERN int _api__everest_get_sysid(const char** value);
PLUGIN_EXTERN int _api__everest_get_refreshrate(double *value);
PLUGIN_EXTERN int _api__everest_get_output_refreshrate (double *value);
PLUGIN_EXTERN int _api__everest_get_retrace_counter(unsigned long *value);
PLUGIN_EXTERN int _api__everest_query_mouse_pos(int win_id, int *xpos, int *ypos);
PLUGIN_EXTERN int _api__everest_get_cur_3d_movement(bool *bMove ,unsigned long *iPos, unsigned long *iDir);
PLUGIN_EXTERN int _api__everest_get_cur_3d_button_pressed(unsigned long *iButton);
PLUGIN_EXTERN int _api__everest_get_window_size(int *width, int *height);
PLUGIN_EXTERN int _api__everest_get_post_window_size(int *width, int *height);
PLUGIN_EXTERN int _api__everest_set_window_colored_cursor(int cursor, short r, short g, short b);
PLUGIN_EXTERN int _api__everest_set_window_cursor(int cursor);
PLUGIN_EXTERN int _api__everest_load_cursor(const char* name, int sizeX, int sizeY, int hotspotX, int hotspotY, const char* bitsArray);
PLUGIN_EXTERN int _api__everest_set_cursor(const char* name);
PLUGIN_EXTERN int _api__everest_set_builtin_cursor(int cursorType);
PLUGIN_EXTERN int _api__everest_get_viewport_by_XY( int xpos, int ypos, int* viewport );
PLUGIN_EXTERN int _api__everest_set_main_viewport_mask( int pos, bool val );
PLUGIN_EXTERN int _api__everest_reset_main_viewport_mask( bool val );
PLUGIN_EXTERN int _api__everest_unproject(int win_id, int container_id, int xpos, int ypos, float *xresult, float *yresult, float *zresult);
PLUGIN_EXTERN int _api__everest_set_crop_values(int channel,int backGroundColor,int cropUp,int cropDown,int cropLeft,int cropRight,int shiftX,int shiftY);
PLUGIN_EXTERN int _api__everest_set_foreground_image(int value);
PLUGIN_EXTERN int _api__everest_get_foreground_image(int *value);
PLUGIN_EXTERN int _api__everest_set_foreground_image_active(bool value);
PLUGIN_EXTERN int _api__everest_get_foreground_image_active(bool *value);
PLUGIN_EXTERN int _api__everest_event_sample(bool onoff);
PLUGIN_EXTERN int _api__everest_event_write(void);
PLUGIN_EXTERN int _api__everest_event_reset(void);
PLUGIN_EXTERN int _api__everest_event_debug_flags(unsigned int flags);
PLUGIN_EXTERN int _api__everest_set_user_area_params(int x, int y, int width, int height);
PLUGIN_EXTERN int _api__everest_get_user_area_params(int *x, int *y, int *width, int *height);
PLUGIN_EXTERN int _api__everest_set_user_area_active(bool value);
PLUGIN_EXTERN int _api__everest_get_user_area_active(bool *value);
PLUGIN_EXTERN int _api__everest_get_current_viewport();
PLUGIN_EXTERN int _api__everest_is_in_viewport();
PLUGIN_EXTERN const char* _api__everest_config_convert_path(const char* orig_path);
PLUGIN_EXTERN int _api__everest_is_feature_enabled(int feature, bool *enabled);
PLUGIN_EXTERN int _api__everest_get_scene(int editor , int layer ,int *sceneId);
PLUGIN_EXTERN int _api__everest_set_scene(int editor , int layer, const char *scene);
PLUGIN_EXTERN int _api__everest_set_scene_by_id(int editor , int layer, int sceneId);
PLUGIN_EXTERN int _api__everest_load_scene( const char *scene,int *sceneId);
PLUGIN_EXTERN int _api__everest_unload_scene(const char *scene);
PLUGIN_EXTERN int _api__everest_unload_scene_by_id(int id);

PLUGIN_EXTERN int _api__everest_set_post_layer_data(int editor,int ilayer, bool active, int iFrameNumber, int iSpare , int fSpare);
PLUGIN_EXTERN int _api__everest_is_importable_picture(const char *imageName);
PLUGIN_EXTERN int _api__everest_import_image(const char *imageName,int *format , int *width , int *height , unsigned char **data);
PLUGIN_EXTERN int _api__everest_done_import_image();
PLUGIN_EXTERN int _api__everest_get_data_root_dir(const char **chDir);
PLUGIN_EXTERN int _api__everest_get_aspect(float *value);
PLUGIN_EXTERN int _api__everest_get_out_renderer_size(int *w , int *h);
PLUGIN_EXTERN int _api__everest_get_computer_type();
PLUGIN_EXTERN int _api__everest_get_panasonic_video_data(int x, int y, int width,int height, unsigned char ** data );
PLUGIN_EXTERN int _api__everest_get_current_window_size(int *width, int *height);
PLUGIN_EXTERN int _api__everest_get_viz_editor_type(int *iEditorType);
PLUGIN_EXTERN int _api__everest_get_video_out_type(int *iVideoOutType);
PLUGIN_EXTERN int _api__everest_get_onair_preview_window(int* value);
PLUGIN_EXTERN int _api__everest_get_onair_preview_window_size(int *width, int *height);
PLUGIN_EXTERN int _api__everest_set_show_object_bounding_box(bool v);
PLUGIN_EXTERN int _api__everest_set_show_object_motion_path(bool v);
PLUGIN_EXTERN int _api__everest_get_show_object_bounding_box(bool *v);
PLUGIN_EXTERN int _api__everest_get_show_object_motion_path(bool *v);

PLUGIN_EXTERN int _api__everest_set_post_start_time(int editor ,float fTime);
PLUGIN_EXTERN int _api__everest_set_post_end_time(int editor ,float fTime);
PLUGIN_EXTERN int _api__everest_get_post_start_time(int editor, float *fTime);
PLUGIN_EXTERN int _api__everest_get_post_end_time(int editor, float *fTime);
PLUGIN_EXTERN int _api__everest_set_post_device(int editor ,int id);
PLUGIN_EXTERN int _api__everest_get_post_device(int editor ,int *id);
PLUGIN_EXTERN int _api__everest_set_post_clip_name(int editor, const char * chName);
PLUGIN_EXTERN int _api__everest_get_post_clip_name(int editor, const char **chName);
PLUGIN_EXTERN int _api__everest_post_record(int editor,bool bVal);
PLUGIN_EXTERN int _api__everest_get_viz_font_encoding(int* value);
PLUGIN_EXTERN int _api__everest_getMapServerParameters(bool *bActive , const char ** ServerIp,
                                                const char ** UserName,const char ** Password,const char ** DefaultProject,
                                                int *iDefaultImageWidth, int *iDefaultImageHeight) ;
PLUGIN_EXTERN int _api__everest_setMapServerParameters(bool bActive , const char * ServerIp,
                                                const char * UserName,const char * Password,const char * DefaultProject,
                                                int iDefaultImageWidth, int iDefaultImageHeight);

PLUGIN_EXTERN int _api__everest_get_force_zbuffer_enabled(bool *bVal);
PLUGIN_EXTERN int _api__everest_draw_scene_on_air(bool bVal);

PLUGIN_EXTERN int _api__everest_get_force_zbuffer_enabled(bool *bVal);
PLUGIN_EXTERN int _api__everest_send_feedback_command(const char* str);
PLUGIN_EXTERN int _api__everest_get_command_number(int* commandNumber);
PLUGIN_EXTERN int _api__everest_get_custom_setting(const char * setting, const char ** value);
PLUGIN_EXTERN int _api__everest_set_custom_setting(const char * setting, const char * value);
PLUGIN_EXTERN int _api__everest_viz_printf(const char * fmt, va_list args);

PLUGIN_EXTERN int _api__everest_decouple_sound_volume(int Channel , bool Decouple) ;
PLUGIN_EXTERN int _api__everest_sound_volume(int Channel , float Volume ) ;


// POOL
PLUGIN_EXTERN int _api__pool_pool_exist(const char *name);
PLUGIN_EXTERN int _api__pool_get_pool(const char *name, int *returnid);
PLUGIN_EXTERN int _api__pool_item_exist(int pool_id, const char *name);
PLUGIN_EXTERN int _api__pool_create_item(int pool_id, int *obj_id);
PLUGIN_EXTERN int _api__pool_save(int pool_id, const char *name, int obj_id);
PLUGIN_EXTERN int _api__pool_delete(int pool_id, const char *name);
PLUGIN_EXTERN int _api__pool_get_object(int pool_id, const char *name, int *obj_id);
PLUGIN_EXTERN int _api__pool_done_object(int pool_id,int obj_id);


// just for debugging
PLUGIN_EXTERN int _api__pools_print_pool_info();

// CLOCK
PLUGIN_EXTERN int _api__clock_get_clock(const int clock_id, int *object_id);
PLUGIN_EXTERN int _api__clock_set_time(const int object_id, const double time);
PLUGIN_EXTERN int _api__clock_get_time(const int object_id, double *time);
PLUGIN_EXTERN int _api__clock_start(const int object_id);
PLUGIN_EXTERN int _api__clock_stop(const int object_id);
PLUGIN_EXTERN int _api__clock_continue(const int object_id);
PLUGIN_EXTERN int _api__clock_get_is_running(const int object_id, bool *flag);
PLUGIN_EXTERN int _api__clock_get_limit(const int object_id, double *value);
PLUGIN_EXTERN int _api__clock_set_limit(const int object_id, const double value);
PLUGIN_EXTERN int _api__clock_add_time_diff(const int object_id, const double value);
PLUGIN_EXTERN int _api__clock_get_direction(const int object_id, int *dir);
PLUGIN_EXTERN int _api__clock_set_direction(const int object_id, const int dir);


// handle the sensor stuff here
PLUGIN_EXTERN int _api__get_sensor_id(int* sensor_id, const char* sensor_name, const char*channel_name);
PLUGIN_EXTERN int _api__get_free_sensor_id(int* sensor_id);

PLUGIN_EXTERN int _api__set_sensor_active(int sensor_id, bool active);
PLUGIN_EXTERN int _api__get_sensor_active(int sensor_id, bool* active);
PLUGIN_EXTERN int _api__set_sensor_type(int sensor_id, int type);
PLUGIN_EXTERN int _api__get_sensor_type(int sensor_id, int* type);
PLUGIN_EXTERN int _api__set_sensor_sensor_name(int sensor_id, const char* sensor_name);
PLUGIN_EXTERN int _api__get_sensor_sensor_name(int sensor_id, const char** sensor_name);
PLUGIN_EXTERN int _api__set_sensor_channel_name(int sensor_id, const char* channel_name);
PLUGIN_EXTERN int _api__get_sensor_channel_name(int sensor_id, const char** channel_name);

//ePLUGIN_EXTERN int _api__vertex_unproject(

// the essential part of the solver algorithm for viz sports
PLUGIN_EXTERN double _api__solve_calc_l2_froml1a(double l1,double f,double a,double sign);
PLUGIN_EXTERN double _api__solve_calc_a_froml1l2(double l1, float *m1, double l2, float *m2);
/*
PLUGIN_EXTERN int _api__solve_pyramid2(double l1max,double l1min, double &l1, 
                                       double b,
                                       double &l2, float *m2,
                                       double &l3, float *m3,
                                       double f3, double a,double l2sign,
                                       double h3, double c,double l3sign);
*/
#if 0
#define API_SENSOR_DATA_SET_PROT(what) \
    PLUGIN_EXTERN int _api__set_sensor_data_##what(int sensor_id, ##what value);
#define API_SENSOR_DATA_GET_PROT(what) \
    PLUGIN_EXTERN int _api__get_sensor_data_##what(int sensor_id, ##what * value);
API_SENSOR_DATA_SET_PROT(bool);
API_SENSOR_DATA_SET_PROT(int);
API_SENSOR_DATA_SET_PROT(float);
API_SENSOR_DATA_SET_PROT(double);
API_SENSOR_DATA_GET_PROT(bool);
API_SENSOR_DATA_GET_PROT(int);
API_SENSOR_DATA_GET_PROT(float);
API_SENSOR_DATA_GET_PROT(double);
#endif

PLUGIN_EXTERN int _api__set_sensor_data_bool  (int sensor_id, bool   value);
PLUGIN_EXTERN int _api__set_sensor_data_int   (int sensor_id, int    value);
PLUGIN_EXTERN int _api__set_sensor_data_float (int sensor_id, float  value);
PLUGIN_EXTERN int _api__set_sensor_data_double(int sensor_id, double value);
PLUGIN_EXTERN int _api__get_sensor_data_bool  (int sensor_id, bool   * value);
PLUGIN_EXTERN int _api__get_sensor_data_int   (int sensor_id, int    * value);
PLUGIN_EXTERN int _api__get_sensor_data_float (int sensor_id, float  * value);
PLUGIN_EXTERN int _api__get_sensor_data_double(int sensor_id, double * value);


// EXPERT
PLUGIN_EXTERN int _api__get_expert_backside(int object_id, bool *value);
PLUGIN_EXTERN int _api__set_expert_backside(int object_id, bool value);
PLUGIN_EXTERN int _api__get_expert_wireframe(int object_id, bool *value);
PLUGIN_EXTERN int _api__set_expert_wireframe(int object_id, bool value);
PLUGIN_EXTERN int _api__get_expert_outline(int object_id, bool *value);
PLUGIN_EXTERN int _api__set_expert_outline(int object_id, bool value);
PLUGIN_EXTERN int _api__get_expert_twosided_lighting(int object_id, bool *value);
PLUGIN_EXTERN int _api__set_expert_twosided_lighting(int object_id, bool value);
PLUGIN_EXTERN int _api__get_expert_zbuffer_draw(int object_id, bool *value);
PLUGIN_EXTERN int _api__set_expert_zbuffer_draw(int object_id, bool value);
PLUGIN_EXTERN int _api__get_expert_line_antialiasing(int object_id, bool *value);
PLUGIN_EXTERN int _api__set_expert_line_antialiasing(int object_id, bool value);
PLUGIN_EXTERN int _api__get_expert_separate_specular(int object_id, bool *value);
PLUGIN_EXTERN int _api__set_expert_separate_specular(int object_id, bool value);
PLUGIN_EXTERN int _api__get_expert_wireframe_width(int object_id, float *value);
PLUGIN_EXTERN int _api__set_expert_wireframe_width(int object_id, float value);
PLUGIN_EXTERN int _api__get_expert_mirror(int object_id, int *value);
PLUGIN_EXTERN int _api__set_expert_mirror(int object_id, int value);
PLUGIN_EXTERN int _api__get_expert_render_mode(int object_id, int *value);
PLUGIN_EXTERN int _api__set_expert_render_mode(int object_id, int value);
PLUGIN_EXTERN int _api__get_expert_transparency_mode(int object_id, int *value);
PLUGIN_EXTERN int _api__set_expert_transparency_mode(int object_id, int value);
PLUGIN_EXTERN int _api__get_expert_shade_model(int object_id, int *value);
PLUGIN_EXTERN int _api__set_expert_shade_model(int object_id, int value);
PLUGIN_EXTERN int _api__expert_set_nof_render_loops(int object_id,int iVal);
PLUGIN_EXTERN int _api__expert_get_nof_render_loops(int object_id,int *iVal);



// MASK
PLUGIN_EXTERN int _api__get_mask_layer(int object_id, int *value);
PLUGIN_EXTERN int _api__set_mask_layer(int object_id, int value);

// MASK_TARGET
PLUGIN_EXTERN int _api__get_mask_target_layer(int object_id, int *value);
PLUGIN_EXTERN int _api__set_mask_target_layer(int object_id, int value);

// CLIPPER
PLUGIN_EXTERN int _api__get_clipperid(int clipper_number, char* object, int type); 

PLUGIN_EXTERN int _api__get_clipper_active(int object_id, int *value);
PLUGIN_EXTERN int _api__set_clipper_active(int object_id, int value);

PLUGIN_EXTERN int _api__get_clipper_show(int object_id, bool *value);
PLUGIN_EXTERN int _api__set_clipper_show(int object_id, bool value);
PLUGIN_EXTERN int _api__get_clipper_reverse(int object_id, bool *value);
PLUGIN_EXTERN int _api__set_clipper_reverse(int object_id, bool value);

PLUGIN_EXTERN int _api__get_clipper_container(int object_id, int *cont);
PLUGIN_EXTERN int _api__set_clipper_container(int object_id, int cont);

PLUGIN_EXTERN int _api__get_clipper_track_container_active(int object_id, bool *value);
PLUGIN_EXTERN int _api__set_clipper_track_container_active(int object_id, bool value);
PLUGIN_EXTERN int _api__clipper_get_position(int object_id, int *value);
PLUGIN_EXTERN int _api__clipper_set_position(int object_id, int value);
PLUGIN_EXTERN int _api__clipper_get_rotation(int object_id, int *value);
PLUGIN_EXTERN int _api__clipper_set_rotation(int object_id, int value);



// CLIPPER_TARGET
PLUGIN_EXTERN int _api__get_clipper_target_planes(int object_id, int *value);
PLUGIN_EXTERN int _api__set_clipper_target_planes(int object_id, int value);


// OGL
PLUGIN_EXTERN int _api__ogl_glEnable(int cap);
PLUGIN_EXTERN int _api__ogl_glDisable(int cap);
PLUGIN_EXTERN int _api__ogl_glSampleMask(float mask, bool invert);
PLUGIN_EXTERN int _api__ogl_glPolygonMode(int face, int mode);
PLUGIN_EXTERN int _api__ogl_glLightModel(int pname, float param);
PLUGIN_EXTERN int _api__ogl_glLineWidth(float width);
PLUGIN_EXTERN int _api__ogl_glDepthMask(bool value);
PLUGIN_EXTERN int _api__ogl_glFrontFace(int mode);
PLUGIN_EXTERN int _api__ogl_glBlendFunc(int sfactor, int dfactor);
PLUGIN_EXTERN int _api__ogl_glBlendFuncSeparate(int sfactor_rgb, int dfactor_rgb,
                                             int sfactor_alpha, int dfactor_alpha);
PLUGIN_EXTERN int _api__ogl_glBlendEquation(int mode);
PLUGIN_EXTERN int _api__ogl_glMaterialfv (int face, int pname, const float *params);
PLUGIN_EXTERN int _api__ogl_glDepthFunc(int mode);
PLUGIN_EXTERN int _api__ogl_glShadeModel(int mode);

PLUGIN_EXTERN int _api__get_director_id_by_name(char *name);
PLUGIN_EXTERN int _api__stage_start_animation(int object_id);
PLUGIN_EXTERN int _api__stage_start_animation_rev(int object_id);
PLUGIN_EXTERN int _api__stage_stop_animation(int object_id);
PLUGIN_EXTERN int _api__stage_continue_animation(int object_id);
PLUGIN_EXTERN int _api__stage_continue_animation_rev(int object_id);
PLUGIN_EXTERN int _api__stage_get_animation_frame(int object_id, double *frame);
PLUGIN_EXTERN int _api__stage_set_animation_frame(int object_id, double frame);
PLUGIN_EXTERN int _api__stage_get_time_set_by_show_command(int object_id, double *time);

PLUGIN_EXTERN int _api__stage_get_director(int object_id, const char *name, int *dir_id);
PLUGIN_EXTERN int _api__stage_add_director(int object_id, const char *name, int *dir_id);
PLUGIN_EXTERN int _api__stage_get_timeline(int object_id, double* time);
PLUGIN_EXTERN int _api__stage_set_timeline(int object_id, double time);

PLUGIN_EXTERN int _api__stage_get_director_list(int object_id, int  director_id [], int size_array) ;


PLUGIN_EXTERN int _api__director_set_name(int object_id, const char *name);
PLUGIN_EXTERN int _api__director_get_name(int object_id, const char **name);

PLUGIN_EXTERN int _api__director_start_animation(int object_id);
PLUGIN_EXTERN int _api__director_start_animation_rev(int object_id);
PLUGIN_EXTERN int _api__director_stop_animation(int object_id);
PLUGIN_EXTERN int _api__director_continue_animation(int object_id);
PLUGIN_EXTERN int _api__director_continue_animation_rev(int object_id);
PLUGIN_EXTERN int _api__director_get_animation_frame(int object_id, double *frame);
PLUGIN_EXTERN int _api__director_set_animation_frame(int object_id, double frame);
PLUGIN_EXTERN int _api__director_get_timeline(int object_id, double* time);
PLUGIN_EXTERN int _api__director_set_timeline(int object_id, double time);
PLUGIN_EXTERN int _api__director_get_offset(int object_id, double* time);
PLUGIN_EXTERN int _api__director_set_offset(int object_id, double time);

PLUGIN_EXTERN int _api__animation_get_start(int object_id, double* time);
PLUGIN_EXTERN int _api__animation_get_end(int object_id, double* time);
PLUGIN_EXTERN int _api__animation_has_animation(int object_id, int* isAnimation);
PLUGIN_EXTERN int _api__animation_get_offset(int object_id, double* time);
PLUGIN_EXTERN int _api__animation_set_offset(int object_id, double time);
PLUGIN_EXTERN int _api__animation_set_timeline(int object_id, double time);
PLUGIN_EXTERN int _api__animation_get_timeline(int object_id, double* time);
PLUGIN_EXTERN int _api__animation_move_keyframe(int object_id, double start, double end, double offset);
PLUGIN_EXTERN int _api__animation_scale_keyFrame(int object_id, double start, double end, double origin, double factor);
PLUGIN_EXTERN int _api__animation_get_channel(int object_id, const char* chan_location, int* channel);
PLUGIN_EXTERN int _api__animation_get_channel_id(int object_id, int chanIndex, int* channel);
PLUGIN_EXTERN int _api__animation_delete_channel(int object_id, const char * sChannelName);
PLUGIN_EXTERN int _api__animation_search_keyframe(int object_id, const char* keyName, int* keyFrame);
PLUGIN_EXTERN int _api__animation_clear(int object_id );


PLUGIN_EXTERN int _api__channel_get_swing(int object_id, int* swing);
PLUGIN_EXTERN int _api__channel_set_swing(int object_id, int swing);
PLUGIN_EXTERN int _api__channel_get_loop(int object_id, int* loop);
PLUGIN_EXTERN int _api__channel_set_loop(int object_id, int loop);
PLUGIN_EXTERN int _api__channel_get_loop_counter(int object_id, int* loopCounter);
PLUGIN_EXTERN int _api__channel_set_loop_counter(int object_id, int loopCounter);
PLUGIN_EXTERN int _api__channel_get_start(int object_id, double* time);
PLUGIN_EXTERN int _api__channel_get_end(int object_id, double* time);
PLUGIN_EXTERN int _api__channel_move_keyframe(int object_id, double start, double end, double offset);
PLUGIN_EXTERN int _api__channel_scale_keyframe(int object_id, double start, double end, double origin, double factor);
PLUGIN_EXTERN int _api__channel_search_keyframe(int object_id, const char* keyFrameName, int* keyframe);
PLUGIN_EXTERN int _api__channel_get_keyframe(int object_id, int keyIndex, int* keyframe);
PLUGIN_EXTERN int _api__channel_get_keyframes_num(int object_id, int* numKeyframes);
PLUGIN_EXTERN int _api__channel_get_name(int object_id, char** channelName);
PLUGIN_EXTERN int _api__channel_get_min(int object_id, double *minValue);
PLUGIN_EXTERN int _api__channel_get_max(int object_id, double* maxValue);
PLUGIN_EXTERN int _api__channel_clear(int object_id);
PLUGIN_EXTERN int _api__channel_create_keyframe(int object_id, double time, int* keyframe);
PLUGIN_EXTERN int _api__channel_delete_keyframe(int object_id, int keyframe);
PLUGIN_EXTERN int _api__channel_set_dummy_animation(int object_id, bool bDummyAnimation);
PLUGIN_EXTERN int _api__channel_get_build_count(int object_id, int* build_count);

PLUGIN_EXTERN int _api__channel_pos_get_frame_by_time(int object_id, double time, float* x, float* y, float* z);
PLUGIN_EXTERN int _api__channel_pos_get_total_path_length(int object_id, double* totalLength);
PLUGIN_EXTERN int _api__channel_pos_get_closed(int object_id, int* closed);
PLUGIN_EXTERN int _api__channel_pos_set_closed(int object_id, int closed);
PLUGIN_EXTERN int _api__channel_pos_set_calculate_direction(int object_id, bool value);
PLUGIN_EXTERN int _api__channel_pos_get_calculate_direction(int object_id, bool* value);
PLUGIN_EXTERN int _api__channel_pos_get_last_direction(int object_id, float* x, float* y, float* z);
PLUGIN_EXTERN int _api__channel_pos_get_direction_by_time(int object_id, double time, float* x, float* y, float* z);

PLUGIN_EXTERN int _api__channel_float_get_frame_by_time(int object_id, double time, float* val);

PLUGIN_EXTERN int _api__keyframe_base_get_name(int object_id, char** keyframeName);
PLUGIN_EXTERN int _api__keyframe_base_set_name(int object_id, const char* keyframeName);
PLUGIN_EXTERN int _api__keyframe_base_get_time(int object_id, double* time);
PLUGIN_EXTERN int _api__keyframe_base_set_time(int object_id, double time);
PLUGIN_EXTERN int _api__keyframe_base_get_type(int object_id, int* keyType);
PLUGIN_EXTERN int _api__keyframe_base_get_channel(int object_id, int* channel);
PLUGIN_EXTERN int _api__keyframe_base_clear(int object_id);

PLUGIN_EXTERN int _api__keyframe_handle_get_left_angle(int object_id, int handle_id, float* leftAngle);
PLUGIN_EXTERN int _api__keyframe_handle_set_left_angle(int object_id, int handle_id, float leftAngle);
PLUGIN_EXTERN int _api__keyframe_handle_get_right_angle(int object_id, int handle_id, float* rightAngle);
PLUGIN_EXTERN int _api__keyframe_handle_set_right_angle(int object_id, int handle_id, float rightAngle);
PLUGIN_EXTERN int _api__keyframe_handle_get_left_weight(int object_id, int handle_id, float* leftWeight);
PLUGIN_EXTERN int _api__keyframe_handle_set_left_weight(int object_id, int handle_id, float leftWeight);
PLUGIN_EXTERN int _api__keyframe_handle_get_right_weight(int object_id, int handle_id, float* rightWeight);
PLUGIN_EXTERN int _api__keyframe_handle_set_right_weight(int object_id, int handle_id, float rightWeight);
PLUGIN_EXTERN int _api__keyframe_handle_get_left_mode(int object_id, int handle_id, int* leftMode);
PLUGIN_EXTERN int _api__keyframe_handle_set_left_mode(int object_id, int handle_id, int leftMode);
PLUGIN_EXTERN int _api__keyframe_handle_get_right_mode(int object_id, int handle_id, int* rightMode);
PLUGIN_EXTERN int _api__keyframe_handle_set_right_mode(int object_id, int handle_id, int rightMode);
PLUGIN_EXTERN int _api__keyframe_handle_get_lock_mode(int object_id, int handle_id, int* lockMode);
PLUGIN_EXTERN int _api__keyframe_handle_set_lock_mode(int object_id, int handle_id, int lockMode);

PLUGIN_EXTERN int _api__keyframe_float_get(int object_id, float* value);
PLUGIN_EXTERN int _api__keyframe_float_set(int object_id, float value);

PLUGIN_EXTERN int _api__keyframe_bool_get(int object_id, int* value);
PLUGIN_EXTERN int _api__keyframe_bool_set(int object_id, int value);

PLUGIN_EXTERN int _api__keyframe_int_get(int object_id, int* value);
PLUGIN_EXTERN int _api__keyframe_int_set(int object_id, int value);

PLUGIN_EXTERN int _api__keyframe_event_get_value(int object_id, int* value);
PLUGIN_EXTERN int _api__keyframe_event_set_value(int object_id, int value);
PLUGIN_EXTERN int _api__keyframe_event_get_direction(int object_id, int* direction);
PLUGIN_EXTERN int _api__keyframe_event_set_direction(int object_id, int direction);
PLUGIN_EXTERN int _api__keyframe_event_get_duration(int object_id, int* duration);
PLUGIN_EXTERN int _api__keyframe_event_set_duration(int object_id, int duration);

PLUGIN_EXTERN int _api__keyframe_color_get(int object_id, float* r, float* g, float* b, float* a);
PLUGIN_EXTERN int _api__keyframe_color_set(int object_id, float r, float g, float b, float a);

PLUGIN_EXTERN int _api__keyframe_xyz_get(int object_id, float* x, float* y, float* z);
PLUGIN_EXTERN int _api__keyframe_xyz_set(int object_id, float x, float y, float z);

PLUGIN_EXTERN int _api__keyframe_xyz_get_locked(int object_id, bool* value);
PLUGIN_EXTERN int _api__keyframe_xyz_set_locked(int object_id, bool value);


#ifdef _3DTF2
// TEXTURE_SERVER
PLUGIN_EXTERN int  _api__tserver_clean();
PLUGIN_EXTERN int  _api__tserver_set_camera(int camera);
PLUGIN_EXTERN int  _api__tserver_get_camera(int* camera);
PLUGIN_EXTERN int  _api__tserver_set_scene(int value);
PLUGIN_EXTERN int  _api__tserver_get_scene(int* value);
PLUGIN_EXTERN int  _api__tserver_new_tile(int x, int y, int w, int h, int sx, int sy, int texture_index, int* value);
PLUGIN_EXTERN int  _api__tserver_set_tile_to_render(int value);
PLUGIN_EXTERN int  _api__tserver_get_empty_space(int w, int h, int* x, int* y, void* tcoords, int* texture_index);
PLUGIN_EXTERN int  _api__tserver_check_empty_space(int w, int h, int num, int* texture_index);
PLUGIN_EXTERN int  _api__tserver_set_pre_render_callback(void* cb);
PLUGIN_EXTERN int  _api__tserver_set_post_render_callback(void* cb);
PLUGIN_EXTERN int  _api__tserver_get_texture(int texture_index, int* value);
PLUGIN_EXTERN int  _api__tserver_set_texture_size(int w, int h);
PLUGIN_EXTERN int  _api__tserver_get_texture_size(int* w, int* h);
PLUGIN_EXTERN int  _api__tserver_get_renderer_size(int* w, int* h);
PLUGIN_EXTERN int  _api__tserver_set_frame(int xl, int xr, int yb, int yt);
PLUGIN_EXTERN int  _api__tserver_enable_frame(bool enable);
PLUGIN_EXTERN int  _api__tserver_set_num_render_times(int times);
PLUGIN_EXTERN int  _api__tserver_dump();


// TEXTURE_TILE
PLUGIN_EXTERN int _api__ttile_calc_tex_coords(int object_id, void* rect);
PLUGIN_EXTERN int _api__ttile_get_size(int object_id, int* x, int* y, int* w, int* h);
PLUGIN_EXTERN int _api__ttile_get_texture(int object_id, int* value);
#endif

// VIEWPORT
PLUGIN_EXTERN int _api__viewport_set_active( int viewportID, int on );
PLUGIN_EXTERN int _api__viewport_get_active( int viewportID, int* on );
PLUGIN_EXTERN int _api__viewport_set_origin( int viewportID, int x, int y );
PLUGIN_EXTERN int _api__viewport_get_origin( int viewportID, int* x, int* y );
PLUGIN_EXTERN int _api__viewport_set_size( int viewportID, int sx, int sy );
PLUGIN_EXTERN int _api__viewport_get_size( int viewportID, int* sx, int* sy );
PLUGIN_EXTERN int _api__viewport_set_camera( int viewportID, int cam );
PLUGIN_EXTERN int _api__viewport_get_camera( int viewportID, int* cam );
PLUGIN_EXTERN int _api__viewport_set_clear_color( int viewportID, float r, float g, float b, float a );
PLUGIN_EXTERN int _api__viewport_get_clear_color( int viewportID, float* r, float* g, float* b, float* a );
PLUGIN_EXTERN int _api__viewport_enable_clear_color( int viewportID, bool enable );
PLUGIN_EXTERN int _api__viewport_enable_clear_depth( int viewportID, bool enable );
PLUGIN_EXTERN int _api__viewport_enable_clear_stencil( int viewportID, bool enable );
PLUGIN_EXTERN int _api__viewport_set_mask( int viewportID, int pos, bool val );
PLUGIN_EXTERN int _api__viewport_reset_mask( int viewportID, bool val );
PLUGIN_EXTERN int _api__viewport_enable_color_mask( int viewportID, bool enable );
PLUGIN_EXTERN int _api__viewport_set_color_mask( int viewportID, bool r, bool g, bool b, bool a );
PLUGIN_EXTERN int _api__viewport_enable_stereo( int viewportID, bool enable );
PLUGIN_EXTERN int _api__viewport_set_stereo_buffer( int viewportID, int buffer );
PLUGIN_EXTERN int _api__viewport_set_camera_crop( int viewportID, bool isCrop);
PLUGIN_EXTERN int _api__viewport_get_camera_crop( int viewportID, bool& isCrop);
PLUGIN_EXTERN int _api__viewport_set_camera_crop_offset(int viewportID, float xOffset, float yOffset);
PLUGIN_EXTERN int _api__viewport_get_camera_crop_offset(int viewportID, float& xOffset, float& yOffset);
PLUGIN_EXTERN int _api__viewport_set_camera_crop_size(int viewportID, float xSize, float ySize);
PLUGIN_EXTERN int _api__viewport_get_camera_crop_size(int viewportID, float& xSize, float& ySize);

PLUGIN_EXTERN int _api__viewport_set_camera_use_auto_aspect(int viewportID, bool isAutoAspect);
PLUGIN_EXTERN int _api__viewport_get_camera_use_auto_aspect(int viewportID, bool& isAutoAspect);
PLUGIN_EXTERN int _api__viewport_set_camera_use_pos_offset(int viewportID, bool isPosOffset);
PLUGIN_EXTERN int _api__viewport_get_camera_use_pos_offset(int viewportID, bool& isPosOffset);
PLUGIN_EXTERN int _api__viewport_set_camera_use_dir_offset(int viewportID, bool isDirOffset);
PLUGIN_EXTERN int _api__viewport_get_camera_use_dir_offset(int viewportID, bool& isDirOffset);
PLUGIN_EXTERN int _api__viewport_set_camera_use_center_offset(int viewportID, bool isCenterOffset);
PLUGIN_EXTERN int _api__viewport_get_camera_use_center_offset(int viewportID, bool& isCenterOffset);
PLUGIN_EXTERN int _api__viewport_set_camera_dir_offset(int viewportID, float x, float y, float z);
PLUGIN_EXTERN int _api__viewport_get_camera_dir_offset(int viewportID, float& x, float& y, float& z);
PLUGIN_EXTERN int _api__viewport_set_camera_pos_offset(int viewportID, float x, float y, float z);
PLUGIN_EXTERN int _api__viewport_get_camera_pos_offset(int viewportID, float& x, float& y, float& z);
PLUGIN_EXTERN int _api__viewport_set_camera_center_offset(int viewportID, float xOffset, float yOffset);
PLUGIN_EXTERN int _api__viewport_get_camera_center_offset(int viewportID, float& xOffset, float& yOffset);


// WINDOW_MASK
PLUGIN_EXTERN int _api__get_window_mask_position(int object_id, float *xpos, float *ypos);
PLUGIN_EXTERN int _api__set_window_mask_position(int object_id, float xpos, float ypos);
PLUGIN_EXTERN int _api__get_window_mask_size(int object_id, float *width, float *height);
PLUGIN_EXTERN int _api__set_window_mask_size(int object_id, float width, float height);
PLUGIN_EXTERN int _api__get_window_mask_inherit(int object_id, bool *value);
PLUGIN_EXTERN int _api__set_window_mask_inherit(int object_id, bool value);
PLUGIN_EXTERN int _api__get_window_mask_container(int object_id, int *cont);
PLUGIN_EXTERN int _api__set_window_mask_container(int object_id, int cont);
PLUGIN_EXTERN int _api__get_window_mask_track_container_active(int object_id, bool *value);
PLUGIN_EXTERN int _api__set_window_mask_track_container_active(int object_id, bool value);

// GEOREF
PLUGIN_EXTERN bool _api__georef_lonLat2xy(int object_id,
    double longitude, double latitude, double height, float& tx, float& ty, float& tz);
PLUGIN_EXTERN bool _api__georef_xy2LonLat(int object_id,
    float tx, float ty, float tz, double& longitude, double& latitude, double& height);

PLUGIN_EXTERN bool _api__georef_lonLat2xyNormalized(int object_id,
    double longitude, double latitude, double height, float& tx, float& ty, float& tz);
PLUGIN_EXTERN bool _api__georef_xy2LonLatNormalized(int object_id,
    float tx, float ty, float tz, double& longitude, double& latitude, double& height);

PLUGIN_EXTERN bool _api__georef_lonLat2xyModel(int object_id,
    double longitude, double latitude, double height, float& tx, float& ty, float& tz);
PLUGIN_EXTERN bool _api__georef_xy2LonLatModel(int object_id,
    float tx, float ty, float tz, double& longitude, double& latitude, double& height);

PLUGIN_EXTERN bool _api__georef_getLonLatBBox(int object_id, double& minLon, double& maxLon, double& minLat, double& maxLat);

PLUGIN_EXTERN void _api__georef_get_type(int object_id, int* georefType);
PLUGIN_EXTERN void _api__georef_set_type(int object_id, int georefType);
PLUGIN_EXTERN void _api__georef_get_subtype(int object_id, int* georefSubType);
PLUGIN_EXTERN void _api__georef_set_subtype(int object_id, int georefSubType);
PLUGIN_EXTERN void _api__georef_getParameterLong(int object_id, const char* paramName, long& value); 
PLUGIN_EXTERN void _api__georef_setParameterLong(int object_id, const char* paramName, long value);
PLUGIN_EXTERN void _api__georef_getParameterFloat(int object_id, const char* paramName, float& value); 
PLUGIN_EXTERN void _api__georef_setParameterFloat(int object_id, const char* paramName, float value);
PLUGIN_EXTERN void _api__georef_getParameterDouble(int object_id, const char* paramName, double& value); 
PLUGIN_EXTERN void _api__georef_setParameterDouble(int object_id, const char* paramName, double value);
PLUGIN_EXTERN void _api__georef_getParameterString(int object_id, const char* paramName, const char* str, int maxSize); 
PLUGIN_EXTERN void _api__georef_setParameterString(int object_id, const char* paramName, const char* str, int maxSize);
PLUGIN_EXTERN long _api__georef_getChangeID(int object_id);
PLUGIN_EXTERN int _api__georef_copy_properties(int object_id, int value);

// ContainerFx
PLUGIN_EXTERN int _api__container_fx_set_position(int object_id, float x, float y, float z);
PLUGIN_EXTERN int _api__container_fx_get_position(int object_id, float& x, float& y, float& z);
PLUGIN_EXTERN int _api__container_fx_set_position_mode(int object_id, int positionMode);
PLUGIN_EXTERN int _api__container_fx_get_position_mode(int object_id, int& positionMode);
PLUGIN_EXTERN int _api__container_fx_set_rotation(int object_id, float x, float y, float z);
PLUGIN_EXTERN int _api__container_fx_get_rotation(int object_id, float& x, float& y, float& z);
PLUGIN_EXTERN int _api__container_fx_set_rotation_mode(int object_id, int rotationMode);
PLUGIN_EXTERN int _api__container_fx_get_rotation_mode(int object_id, int& rotationMode);
PLUGIN_EXTERN int _api__container_fx_set_scaling(int object_id, float x, float y, float z);
PLUGIN_EXTERN int _api__container_fx_get_scaling(int object_id, float& x, float& y, float& z);
PLUGIN_EXTERN int _api__container_fx_set_scaling_mode(int object_id, int scalingMode);
PLUGIN_EXTERN int _api__container_fx_get_scaling_mode(int object_id, int& scalingMode);
PLUGIN_EXTERN int _api__container_fx_set_center_x_mode(int object_id, int centerMode);
PLUGIN_EXTERN int _api__container_fx_get_center_x_mode(int object_id, int& centerMode);
PLUGIN_EXTERN int _api__container_fx_set_center_y_mode(int object_id, int centerMode);
PLUGIN_EXTERN int _api__container_fx_get_center_y_mode(int object_id, int& centerMode);
PLUGIN_EXTERN int _api__container_fx_set_center_z_mode(int object_id, int centerMode);
PLUGIN_EXTERN int _api__container_fx_get_center_z_mode(int object_id, int& centerMode);
PLUGIN_EXTERN int _api__container_fx_set_color(int object_id, float r, float g, float b, float a);
PLUGIN_EXTERN int _api__container_fx_get_color(int object_id, float& r, float& g, float& b, float& a);
PLUGIN_EXTERN int _api__container_fx_set_color_mode(int object_id, int colorMode);
PLUGIN_EXTERN int _api__container_fx_get_color_mode(int object_id, int& colorMode);
PLUGIN_EXTERN int _api__container_fx_set_alpha(int object_id, float alpha);
PLUGIN_EXTERN int _api__container_fx_get_alpha(int object_id, float& alpha);
PLUGIN_EXTERN int _api__container_fx_set_alpha_mode(int object_id, int alphaMode);
PLUGIN_EXTERN int _api__container_fx_get_alpha_mode(int object_id, int& alphaMode);
PLUGIN_EXTERN int _api__container_fx_set_active(int object_id, bool active);
PLUGIN_EXTERN int _api__container_fx_get_active(int object_id, bool& active);
PLUGIN_EXTERN int _api__container_fx_reset(int object_id);



PLUGIN_EXTERN void _api__set_render_function_parameters(void* pEditor, bool bUseDisplayList, bool bWireframe, bool bBackFace, 
                int *viewport, bool* valid_planes, bool bKeyOnly, bool bBlendAllowed);

// TEXTURE_RENDERER
PLUGIN_EXTERN int _api__texture_renderer_reset();
PLUGIN_EXTERN int _api__texture_renderer_get_current_camera_offsets(float *fCropX , float *fCropY ,float *fOffsetX , float *fOffsetY);
PLUGIN_EXTERN int _api__texture_renderer_get_render_size(int *x , int *y);


PLUGIN_EXTERN GLboolean _api__context_valid();
PLUGIN_EXTERN GLboolean _api__context_multisampled();
PLUGIN_EXTERN GLboolean _api__context_get_GL_BLEND();
PLUGIN_EXTERN GLboolean _api__context_get_GL_DEPTH_TEST();
PLUGIN_EXTERN GLboolean _api__context_get_GL_CULL_FACE();
PLUGIN_EXTERN GLboolean _api__context_get_GL_NORMALIZE();
PLUGIN_EXTERN GLboolean _api__context_get_GL_ALPHA_TEST();
PLUGIN_EXTERN GLboolean _api__context_get_GL_LINE_STIPPLE();
PLUGIN_EXTERN GLboolean _api__context_get_GL_LINE_SMOOTH();
PLUGIN_EXTERN GLboolean _api__context_get_GL_LOGIC_OP();
PLUGIN_EXTERN GLboolean _api__context_get_GL_STENCIL_TEST();
PLUGIN_EXTERN void      _api__context_get_GL_CLIP_PLANES(GLboolean state[6]);
PLUGIN_EXTERN GLboolean _api__context_get_GL_CLIP_PLANE0();
PLUGIN_EXTERN GLboolean _api__context_get_GL_CLIP_PLANE1();
PLUGIN_EXTERN GLboolean _api__context_get_GL_CLIP_PLANE2();
PLUGIN_EXTERN GLboolean _api__context_get_GL_CLIP_PLANE3();
PLUGIN_EXTERN GLboolean _api__context_get_GL_CLIP_PLANE4();
PLUGIN_EXTERN GLboolean _api__context_get_GL_CLIP_PLANE5();
PLUGIN_EXTERN GLboolean _api__context_get_GL_LIGHTING();
PLUGIN_EXTERN GLboolean _api__context_get_GL_LIGHT_MODEL_TWO_SIDE();
PLUGIN_EXTERN GLboolean _api__context_get_GL_LIGHT_MODEL_LOCAL_VIEWER();
PLUGIN_EXTERN void      _api__context_get_GL_LIGHTS(GLboolean state[8]);
PLUGIN_EXTERN GLboolean _api__context_get_GL_LIGHT0();
PLUGIN_EXTERN GLboolean _api__context_get_GL_LIGHT1();
PLUGIN_EXTERN GLboolean _api__context_get_GL_LIGHT2();
PLUGIN_EXTERN GLboolean _api__context_get_GL_LIGHT3();
PLUGIN_EXTERN GLboolean _api__context_get_GL_LIGHT4();
PLUGIN_EXTERN GLboolean _api__context_get_GL_LIGHT5();
PLUGIN_EXTERN GLboolean _api__context_get_GL_LIGHT6();
PLUGIN_EXTERN GLboolean _api__context_get_GL_LIGHT7();
PLUGIN_EXTERN GLboolean _api__context_get_GL_POLYGON_MODE();
PLUGIN_EXTERN GLboolean _api__context_get_GL_FRONT_FACE();
PLUGIN_EXTERN GLboolean _api__context_get_GL_DEPTH_MASK();
PLUGIN_EXTERN GLenum    _api__context_get_GL_DEPTH_FUNC();
PLUGIN_EXTERN GLenum    _api__context_get_GL_BLEND_SFACTOR();
PLUGIN_EXTERN GLenum    _api__context_get_GL_BLEND_DFACTOR();
PLUGIN_EXTERN GLenum    _api__context_get_GL_BLEND_EQUATION();
PLUGIN_EXTERN GLenum    _api__context_get_GL_SHADE_MODEL();
PLUGIN_EXTERN float     _api__context_get_GL_LINE_WIDTH();
PLUGIN_EXTERN GLboolean _api__context_get_GL_TEXTURE_ENABLED(int);
PLUGIN_EXTERN GLenum    _api__context_get_GL_TEXTURE_ENVIRONMENT(int);
PLUGIN_EXTERN GLenum    _api__context_get_GL_TEXTURE_TARGET(int);
PLUGIN_EXTERN GLenum    _api__context_get_GL_TEXTURE_COMPONENTS(int);
PLUGIN_EXTERN GLenum    _api__context_get_GL_TEXTURE_FORMAT(int);
PLUGIN_EXTERN OGL_CONTEXT::eTextureCoordGen _api__context_get_GL_TEXTURE_COORD_GEN(int);
PLUGIN_EXTERN GLenum    _api__context_get_GL_TEXTURE_TYPE(int);
PLUGIN_EXTERN GLenum    _api__context_get_GL_TEXTURE_COMPRESSION(int);
PLUGIN_EXTERN OGL_CONTEXT::eTextureQuality _api__context_get_GL_TEXTURE_QUALITY(int);
PLUGIN_EXTERN int       _api__context_get_GL_TEXTURE_IMAGE(int);
PLUGIN_EXTERN void      _api__context_get_GL_TEXTURE_SIZE(int, int*, int*);
PLUGIN_EXTERN void      _api__context_get_material_ambient(float*, float*, float*);
PLUGIN_EXTERN void      _api__context_get_material_diffuse(float*, float*, float*);
PLUGIN_EXTERN void      _api__context_get_material_specular(float*, float*, float*);
PLUGIN_EXTERN void      _api__context_get_material_emission(float*, float*, float*);
PLUGIN_EXTERN float     _api__context_get_material_shininess();
PLUGIN_EXTERN float     _api__context_get_material_alpha();
PLUGIN_EXTERN void      _api__context_get_viewport(int*, int*, int*, int*);
PLUGIN_EXTERN void      _api__context_get_window_size( int*, int*);


// SHADER
PLUGIN_EXTERN int _api__set_shader_params(int object_id, int data_type, char* name, int offset, void* data, int max, int min);
PLUGIN_EXTERN int _api__set_shader_params_2(int object_id, int data_type, char* name, int offset, void* data, int max, int min,int iId, bool bNotify);
PLUGIN_EXTERN int _api__get_shader_params(int object_id, int data_type, char* name, int offset, void* data);
PLUGIN_EXTERN int _api__shader_dispatcher(int object_id, unsigned long msg, unsigned long param, unsigned long& ret);
PLUGIN_EXTERN int _api__shader_active(int object_id, int value);


#ifdef __cplusplus
}   // extern "C"
#endif

#endif  // !__API_FUNCTIONS_H__
