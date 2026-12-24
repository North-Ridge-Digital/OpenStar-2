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

#if ! defined( EV_PLUGIN_PLUGINFUNC_H )
#define EV_PLUGIN_PLUGINFUNC_H

// #include "evPlugin_BASE.h"


// ---------------------------------------------------------------------
// forward decls
// ---------------------------------------------------------------------


#ifdef _WINNT
    #define PLUGINFUNC      extern "C" __declspec(dllexport)
#else
    #define PLUGINFUNC
#endif


// ---------------------------------------------------------------------
//  
// ---------------------------------------------------------------------
#ifdef __cplusplus
extern "C" {
#endif

    //=========================================================================
//  PLUGIN_INIT
//
//    is called during startup of everest to register the plugin
//    
//=========================================================================
PLUGINFUNC void PLUGIN_INIT();

//=========================================================================
//  PLUGIN_INIT_EX
//
//  is called during startup of everest to register the plugin
//

//=========================================================================

PLUGINFUNC int PLUGIN_INIT_EX();
            


//=========================================================================
//  PLUGIN_INIT_FUNCTION
//
//    use to initialize instance specific data;
//    is called only once right before the first execution of 
//    one of the following functions:
//    
//    PLUGIN_EXEC_PER_FIELD
//    PLUGIN_EXEC_PER_FIELD2
//    PLUGIN_NEW_GEOM
//
//=========================================================================
PLUGINFUNC void PLUGIN_INIT_FUNCTION(void *dataptr);

//=========================================================================
//  PLUGIN_CLEANUP_FUNCTION
//
//    is called right before the destruction of a plugin instance
//
//=========================================================================
PLUGINFUNC void PLUGIN_CLEANUP_FUNCTION(void *dataptr);

//=========================================================================
//  PLUGIN_CHANGED_CALLBACK
//
//    is called if a parameter in the GUI was changed
//    par_number is the index of the parameter that was changed
//    this index starts from 0 and increases by each registered parameter
//    calling evRegisterParameter<Type>
//
//=========================================================================
PLUGINFUNC void PLUGIN_CHANGED_CALLBACK(void *dataptr, int par_number);

//=========================================================================
//  PLUGIN_NEW_GEOM
//
//    is called only for geometry plugins,  if it's necessary to
//    rebuild the geometry. LOD is the requested level of detail
//    to be rebuilt
//
//=========================================================================
PLUGINFUNC void PLUGIN_NEW_GEOM(void *dataptr, int LOD);

//=========================================================================
//  PLUGIN_EXEC_PER_FIELD
//
//    plugin type       call time
//    ------------------------------------------------
//    geometry          before geometry is drawn
//    container         before drawing matrix for the container is calculated
//    scene             after animation calculation
//    camera            n/a
//    light             n/a 
//================  =========================================================
PLUGINFUNC void PLUGIN_EXEC_PER_FIELD(void *dataptr);

//=========================================================================
//  PLUGIN_EXEC_PER_FIELD2
//
//    plugin type       call time
//    ------------------------------------------------
//    geometry          never
//    container         never
//    scene             between fetching external camera data
//                      and recomputing the camera matrix
//    camera            n/a
//    light             n/a 
//=========================================================================
PLUGINFUNC void PLUGIN_EXEC_PER_FIELD2(void *dataptr);


//=========================================================================
//  PLUGIN_EXEC_PER_FIELD3
//
//    plugin type       call time
//    ------------------------------------------------
//    geometry          never
//    container         never
//    scene             at the very end of the scene processing
//                      right before swapbuffers
//    camera            n/a
//    light             n/a 
//=========================================================================
PLUGINFUNC void PLUGIN_EXEC_PER_FIELD3(void *dataptr);

//=========================================================================
//  PLUGIN_EXEC_ACTION
//
//    is called if a push button is pressed in the GUI
//=========================================================================
PLUGINFUNC void PLUGIN_EXEC_ACTION(void *dataptr, int handle);

//=========================================================================
//  PLUGIN_LOAD
//
//    is called for each instance after scene loading is complete
//=========================================================================
PLUGINFUNC void PLUGIN_LOAD(void *dataptr);

//=========================================================================
//  PLUGIN_SAVE
//
//    is called for each instance during scene save
//=========================================================================
PLUGINFUNC void PLUGIN_SAVE(void *dataptr);

//=========================================================================
//  PLUGIN_GUI_STATUS
//
//    is called if the GUI wants to get the current status of the 
//    plugin user interface
//
//=========================================================================
PLUGINFUNC void PLUGIN_GUI_STATUS(void *dataptr);


//=========================================================================
//  PLUGIN_PRE_RENDER_OPENGL
//
//  is called before viz renders the geometry of the container
//
//=========================================================================
PLUGINFUNC void PLUGIN_PRE_RENDER_OPENGL(void *dataptr, unsigned long bitmask, float alpha);


//=========================================================================
//  PLUGIN_SCENE_PRE_RENDER_OPENGL
//
//  is called before each editor  renders the scene
//
//=========================================================================
PLUGINFUNC void PLUGIN_SCENE_PRE_RENDER_OPENGL(void* data, int iEditor, int iFrameNumber,int iWidth , int iHeight,long iMask);


// the bitmask states for the OpenGL plugins (works for PLUGIN_RENDER_OPENGL only right now !!!)
#define EV_OGL_DRAW_PLAIN       1
//=========================================================================
//  PLUGIN_RENDER_OPENGL
//
//  is called when viz renders the geometry of the container
//
//=========================================================================
PLUGINFUNC void PLUGIN_RENDER_OPENGL(void *dataptr, unsigned long bitmask, float alpha);

//=========================================================================
//  PLUGIN_POST_RENDER_OPENGL
//
//  is called after viz renders the geometry of the container
//
//=========================================================================
PLUGINFUNC void PLUGIN_POST_RENDER_OPENGL(void *dataptr, unsigned long bitmask, float alpha);

//=========================================================================
//  PLUGIN_SCENE_POST_RENDER_OPENGL
//
//  is called after each editor renders the scene
//
//=========================================================================
PLUGINFUNC void PLUGIN_SCENE_POST_RENDER_OPENGL(void* data, int iEditor, int iFrameNumber,int iWidth , int iHeight,long iMask);



//=========================================================================
//  PLUGIN_RENDER_CONTAINER
//
//  is called when the plugin can render containers from the scene tree.
//
//=========================================================================
PLUGINFUNC void PLUGIN_RENDER_CONTAINER(void *dataptr);

//=========================================================================
//  PLUGIN_COMMAND
//
//  is called for command plugins if they receive a command
//  answer is a string buffer with length buflen
//
//=========================================================================
PLUGINFUNC void PLUGIN_COMMAND(void *dataptr, char *command, char *answer, int buflen);

//=========================================================================
//  PLUGIN_SCENE_STATUS_CHANGE_CALLBACK
//
//  This callback is called when certain status chacnes occur for the scene.
//  *) Layer means in which layer the scene is (i.e front, middle, back).
//  *) Status can be one of the follwoing
//     SCENE_LEAVE_RENDERER  -  scene has left the Rendeerer.
//     SCENE_ENTER_RENDERER  -  scene entered the Renderer.
//  *) BitMask - not used yet.
//=========================================================================
enum  // Scene status enum
{
	SCENE_LEAVE_RENDERER  ,
	SCENE_ENTER_RENDERER  
};
PLUGINFUNC void PLUGIN_SCENE_STATUS_CHANGE_CALLBACK( void *dataptr, int Status, int Layer, unsigned long BitMask );


enum EV_EVENT_TYPES
{
    EV_EVENT_KEY_DN,
    EV_EVENT_KEY_UP,
    EV_EVENT_MOUSE_DN,
    EV_EVENT_MOUSE_UP
};
// I think the button enum is not relevant for anything
// and should be removed 
enum EV_MOUSE_BUTTON
{
    EV_MB_LEFT,
    EV_MB_RIGHT,
    EV_MB_LEFT_AND_RIGHT,
    EV_MIDDLE,
    EV_LEFT_AND_MIDDLE,
    EV_RIGHT_AND_MIDDLE,
    EV_ALL
};

enum
{
    EV_EVENT_TYPE_GRAPHIC = 0x01
};






//=========================================================================
//  PLUGIN_KEYBOARD_CALLBACK
//
//  is called when a keyboard event happens. parameters:
//
//  int win_id .......... window id
//  int onoff ........... true means key was pressed, false means released
//  int key_code ........ the key that was pressed/released (see evIODef.h)
//  ulong time .......... the time when the event happened
//  bool &clear_event ... set this to true if you don't want that other
//                        plugins or viz will process this event
//=========================================================================
PLUGINFUNC void PLUGIN_KEYBOARD_CALLBACK(void *dataptr, int win_id, int onoff, int key_code, unsigned long time, bool &clear_event);

//=========================================================================
//  PLUGIN_MOUSE_CALLBACK
//
//  is called when a mouse event happens. parameters:
//
//  int win_id .......... see above
//  int event ........... if it was a button event or a window enter/leave
//                        event. there are two defines, EV_MOUSE_BUTPRESS (1)
//                        and EV_MOUSE_ENTER (2 ) 
//  int onoff ........... true means button pressed or mouse entered window
//                        false means button released or mouse left window
//  int button .......... which mouse button was pressed/released as defined in enum PLUGIN_MOUSE_CALLBACK_BUTTON
//  int x, int y ........ mouse position
//  ulong key_event....... see below
// key_event will indicate any key pressed  viz checks for during mouse or keyboard callback. 
// Check enum KEY_PRESSED 
// this replaces the time values which was always 0 
//  bool &clear_event ... see above
//=========================================================================

/*  in the case of event VIZ_3D_MOVE us the following code to obtain the movement data 
    VIZ_3DCompress  Translation ;
    Translation.VIZ_3DLong = x ;
    int iXmove,iYmove ,iZmove ;
    iXmove = Translation.VIZ_3DValues.ValueAX;
    iYmove = Translation.VIZ_3DValues.ValueBY;
    iZmove = Translation.VIZ_3DValues.ValueCZ;
    VIZ_3DCompress  Rotation ;
    Rotation.VIZ_3DLong = y ;
    int iXRot,iYRot ,iZRot ;
    iXRot = Rotation.VIZ_3DValues.ValueAX;
    iYRot = Rotation.VIZ_3DValues.ValueBY;
    iZRot = Rotation.VIZ_3DValues.ValueCZ;
*/

enum KEY_PRESSED
{
    VIZ_KEY_NO_KEY           = 0x0000, // CONTROL
    VIZ_KEY_CONTROL          = 0x0001, // LEFT CONTROL ( right contol is used for mode rubber band )
    VIZ_KEY_ALT              = 0x0002, // LEFT ALT
    VIZ_KEY_SHIFT            = 0x0004, // SHIFT
    VIZ_KEY_MOVE             = 0x0008, // C
    VIZ_KEY_ZOOMIN           = 0x0010, // Z
    VIZ_KEY_ZOOMOUT          = 0x0020, // X
    VIZ_KEY_FORCE            = 0x0040, // F
    VIZ_KEY_CAM_POS          = 0x0080, // P
    VIZ_KEY_CAM_ROT          = 0x0100, // I 
    VIZ_KEY_CAM_POS_REL      = 0x0200, // O
    VIZ_KEY_CAM_ZOOM         = 0x0400, // U
    VIZ_KEY_PIVOT_SCALE      = 0x0800, // V
    VIZ_KEY_USE_AXIS_SCALE   = 0x1000, // N
    VIZ_KEY_RUBBER_BAND      = 0x2000,  // RIGHT CONTROL
    VIZ_KEY_RIGHT_ALT        = 0x8000  // RIGHT ALT
};

enum PLUGIN_MOUSE_CALLBACK_BUTTON
{
    VIZ_NO_BUTTON,
    VIZ_MB_LEFT,
    VIZ_MB_MIDDLE,
    VIZ_MB_RIGHT,
    VIZ_MB_WHEEL,
    VIZ_3D_MOVE,
    VIZ_3D_STOP,
    VIZ_3D_BUTTON
 };

struct VIZ_3DCompressData {         /*| Compressed 3D Values |*/
 long ValueAX : 11;
 long ValueBY : 11;
 long ValueCZ : 10;
};
typedef struct _MagellanDataCompress_ MagellanDataCompress;

union VIZ_3DCompress {
 VIZ_3DCompressData VIZ_3DValues;
 unsigned long  VIZ_3DLong;
};
PLUGINFUNC void PLUGIN_MOUSE_CALLBACK(void *dataptr, int win_id, int event, int onoff, int button, int x, int y, unsigned long key_event, bool &clear_event);

//=========================================================================
//  PLUGIN_DISPATCHER_CALLBACK
//
//  is called when other plugin sends message to this plugin. this method for communication
//  purposes between plugins
//
//  unsigned long msg ... message id
//  unsigned long param . messgae parameter
//  unsigned long& ret... return value
//=========================================================================
PLUGINFUNC void PLUGIN_DISPATCHER_CALLBACK(void *dataptr, unsigned long msg, unsigned long param, unsigned long& ret);

//=========================================================================
//  PLUGIN_SET_VIDEO_DATA
//
//  is called when video buffer is valid :
//

//=========================================================================

PLUGINFUNC void PLUGIN_SET_VIDEO_DATA(void *dataptr, unsigned char * videoData,int size_x,
                                                int size_y,int oddOrEven,int glType);
            

//=========================================================================
//  PLUGIN_AFTER_LOAD
//
//  is called after the scene is fully loaded and initialized
//
//=========================================================================
PLUGINFUNC void PLUGIN_AFTER_LOAD(void *dataptr);
            


//=========================================================================
//  PLUGIN_GET_GEOMETRY_STATUS
//
//  a shader can force viz to render geometry with normals, texcoords ...
//  This call also tells viz if the shader renders transparency
//  valid return values are:
//  is_transparent: true or false
//
//  need_normals, need_tex_coords:
//  GEOMETRY_NEED_DONT_CARE     The shader does not want to override the current viz setting
//  GEOMETRY_NEED_YES           The shader must have this property
//  GEOMETRY_NEED_NO            The shader does not need this property
//  e.g. if the shader ALWAYS generates texture coordinates there is no need to render them from viz,
//  so the shader should use PLUGIN_GET_GEOMETRY_STATUS and set need_tex_coords to GEOMETRY_NEED_NO
//=========================================================================
#define GEOMETRY_NEED_DONT_CARE 0
#define GEOMETRY_NEED_YES       1
#define GEOMETRY_NEED_NO        2
PLUGINFUNC void PLUGIN_GET_GEOMETRY_STATUS(void *dataptr, bool& is_transparent, int& need_normals, int& need_tex_coords);

PLUGINFUNC void PLUGIN_GET_SHADER_INSTANCE(void *dataptr, int& iInstance); 


#ifdef __cplusplus
}
#endif

#endif // EV_PLUGIN_PLUGINFUNC_H
